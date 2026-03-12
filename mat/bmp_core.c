/**
 * @file bmp_core.c
 * @brief Mat结构核心实现
 * 
 * 关键实现细节：
 * 1. 内存连续存储，优化缓存访问
 * 2. 引用计数管理，支持浅拷贝
 * 3. ROI支持，避免数据复制
 * 4. 内联函数优化性能关键路径
 */

#include "bmp_core.h"
#include <stdlib.h>
#include <string.h>
#include <assert.h>

// ============================================================================
// 内部数据结构定义（不对外公开）
// ============================================================================

/**
 * @struct MatInternal
 * @brief 图像矩阵的内部实现结构
 * 
 * 此结构在.c文件中定义，对外部不可见。
 * 所有字段都是针对BMP 24位优化设计的。
 */
struct MatInternal {
    // ---------- 基础维度 ----------
    int rows;               ///< 图像高度（行数）
    int cols;               ///< 图像宽度（列数）
    
    // ---------- 内部固定格式（针对BMP 24位优化） ----------
    int channels;           ///< 通道数，固定为3（B,G,R）
    MatDepth depth;         ///< 像素深度，固定为MAT_DEPTH_8U
    MatType public_type;    ///< 对外宣称的类型（可能≠内部实际）
    
    // ---------- 内存布局 ----------
    uint8_t* data;          ///< 像素数据指针（连续内存）
    size_t step;            ///< 每行字节数 = cols * 3
    size_t data_size;       ///< 数据总字节数 = rows * step
    
    // ---------- 内存管理 ----------
    int* refcount;          ///< 引用计数指针（允许多个Mat共享数据）
    bool owns_data;         ///< 是否拥有数据所有权（控制释放）
    
    // ---------- 区域操作 ----------
    struct {
        int x;              ///< ROI左上角X坐标（相对于原图）
        int y;              ///< ROI左上角Y坐标
        int width;          ///< ROI宽度
        int height;         ///< ROI高度
    } roi;
    
    // ---------- 元数据（可选） ----------
    void* user_data;        ///< 用户自定义数据（用户管理内存）
    char* meta_info;        ///< 元信息字符串（如"BGR", "RGB"）
    
    // ---------- 性能标志 ----------
    bool is_continuous;     ///< 数据是否连续存储（无填充）
    bool is_submat;         ///< 是否是子矩阵（共享数据）
};

// ============================================================================
// 内部辅助函数（静态函数，外部不可见）
// ============================================================================

/**
 * @brief 验证创建参数是否有效
 * 
 * @param rows 行数
 * @param cols 列数
 * @param type 类型
 * @return true 参数有效
 * @return false 参数无效
 */
static bool validate_create_params(int rows, int cols, MatType type) {
    if (rows <= 0 || cols <= 0) {
        // 可以在DEBUG版本中使用assert，RELEASE版本返回false
        assert(rows > 0 && cols > 0);
        return false;
    }
    
    // 虽然当前只支持BGR24，但接口设计为接受多种类型
    // 这里记录用户请求的类型，未来扩展时会用到
    (void)type; // 暂时不使用，避免编译器警告
    
    return true;
}

/**
 * @brief 计算BMP行步长（考虑4字节对齐）
 * 
 * @param cols 图像宽度
 * @return size_t 对齐后的行步长
 * 
 * @note BMP格式要求每行字节数必须是4的倍数
 */
static size_t calculate_bmp_stride(int cols) {
    // 计算原始行字节数（3通道 × 像素数）
    size_t row_bytes = cols * 3;
    
    // BMP要求4字节对齐
    const size_t alignment = 4;
     
    // 如果当前字节数不是4的倍数
    if (row_bytes % alignment != 0) {
        // 计算需要添加多少字节才能对齐到4的倍数
        // 公式：对齐值 - (当前值 % 对齐值)
        row_bytes += alignment - (row_bytes % alignment);
    }
    
    return row_bytes;
}

/**
 * @brief 初始化Mat结构的默认值
 * 
 * @param mat 要初始化的Mat指针
 */
static void init_mat_defaults(Mat* mat) {
    mat->channels = 3;               // 固定为BGR三通道
    mat->depth = MAT_DEPTH_8U;       // 固定为8位无符号
    mat->public_type = MAT_TYPE_BGR24; // 默认类型
    
    // 默认拥有数据所有权
    mat->owns_data = true;
    mat->is_submat = false;
    
    // 默认ROI为整个图像
    mat->roi.x = 0;
    mat->roi.y = 0;
    mat->roi.width = mat->cols;
    mat->roi.height = mat->rows;
    
    // 默认数据连续（除非从外部数据创建）
    mat->is_continuous = true;
    
    // 元数据初始化为NULL
    mat->user_data = NULL;
    mat->meta_info = NULL;
}

// ============================================================================
// 公开接口实现
// ============================================================================

Mat* mat_create(int rows, int cols, MatType type) {
    // 1. 参数验证
    if (!validate_create_params(rows, cols, type)) {
        return NULL;
    }
    
    // 2. 分配Mat结构体（使用calloc初始化为0）
    Mat* mat = (Mat*)calloc(1, sizeof(struct MatInternal));
    if (!mat) {
        // 内存分配失败
        return NULL;
    }
    
    // 3. 设置基本维度
    mat->rows = rows;
    mat->cols = cols;
    
    // 4. 初始化默认值
    init_mat_defaults(mat);
    mat->public_type = type; // 记录用户请求的类型
    
    // 5. 计算内存参数
    mat->step = cols * 3;        // 内部使用无填充的步长（更高效）
    mat->data_size = rows * mat->step;
    
    // 6. 分配像素数据内存
    mat->data = (uint8_t*)malloc(mat->data_size);
    if (!mat->data) {
        free(mat);
        return NULL;
    }
    
    // 7. 初始化数据（根据类型）
    if (type == MAT_TYPE_GRAY8) {
        // 灰度图：所有通道设为中灰色
        memset(mat->data, 128, mat->data_size);
    } else {
        // 彩色图：初始化为黑色（BGR都为0）
        memset(mat->data, 0, mat->data_size);
    }
    
    // 8. 设置引用计数
    mat->refcount = (int*)malloc(sizeof(int));
    if (!mat->refcount) {
        free(mat->data);
        free(mat);
        return NULL;
    }
    *(mat->refcount) = 1; // 初始引用计数为1
    
    return mat;
}

Mat* mat_create_from_bgr24(const uint8_t* bgr_data, 
                          int rows, int cols, 
                          size_t stride) {
    // 1. 参数验证
    if (!bgr_data || rows <= 0 || cols <= 0) {
        return NULL;
    }
    
    // 2. 创建Mat结构
    Mat* mat = mat_create(rows, cols, MAT_TYPE_BGR24);
    if (!mat) {
        return NULL;
    }
    
    // 3. 如果外部数据有特殊的步长（如BMP的4字节对齐）
    if (stride > 0 && stride != mat->step) {
        // 外部步长与内部步长不同，需要逐行复制
        uint8_t* dst = mat->data;
        const uint8_t* src = bgr_data;
        
        size_t copy_bytes = cols * 3; // 实际需要复制的字节数
        
        for (int y = 0; y < rows; y++) {
            memcpy(dst, src, copy_bytes);
            dst += mat->step;    // 内部步长
            src += stride;       // 外部步长
        }
        
        // 外部数据有填充，所以内部数据是连续的
        mat->is_continuous = true;
    } else {
        // 步长相同，可以直接内存拷贝
        size_t data_size = rows * mat->step;
        memcpy(mat->data, bgr_data, data_size);
        
        // 如果stride==0，我们不知道数据是否连续
        // 但既然是我们创建的，就认为是连续的
        mat->is_continuous = true;
    }
    
    return mat;
}

Mat* mat_clone(const Mat* src) {
    if (!src) return NULL;
    
    // 1. 创建新Mat（分配新内存）
    Mat* dst = mat_create(src->rows, src->cols, src->public_type);
    if (!dst) return NULL;
    
    // 2. 复制数据
    memcpy(dst->data, src->data, src->data_size);
    
    // 3. 复制ROI信息
    dst->roi = src->roi;
    
    // 4. 复制元数据（浅拷贝）  
    if (src->meta_info) {
        dst->meta_info = strdup(src->meta_info);
    }
    
    // 注意：user_data是用户管理的，不复制
    
    return dst;
}

void mat_release(Mat** mat_ptr) {
    if (!mat_ptr || !*mat_ptr) {
        return; // 安全处理空指针
    }
    
    Mat* mat = *mat_ptr;
    
    // 1. 减少引用计数
    if (mat->refcount && --(*(mat->refcount)) == 0) {
        // 引用计数为0，需要真正释放资源
        
        // 2. 释放像素数据（如果有所有权）
        if (mat->owns_data && mat->data) {
            free(mat->data);
            mat->data = NULL;
        }
        
        // 3. 释放引用计数
        free(mat->refcount);
        mat->refcount = NULL;
        
        // 4. 释放元数据
        if (mat->meta_info) {
            free(mat->meta_info);
            mat->meta_info = NULL;
        }
        
        // 5. 释放Mat结构本身
        free(mat);
    }
    
    // 6. 将原始指针置为NULL，防止野指针
    *mat_ptr = NULL;
}

// ============================================================================
// 属性访问实现
// ============================================================================

int mat_rows(const Mat* mat) {
    return mat ? mat->rows : 0;
}

int mat_cols(const Mat* mat) {
    return mat ? mat->cols : 0;
}

MatType mat_type(const Mat* mat) {
    return mat ? mat->public_type : MAT_TYPE_BGR24;
}

MatDepth mat_depth(const Mat* mat) {
    return mat ? mat->depth : MAT_DEPTH_8U;
}

int mat_channels(const Mat* mat) {
    return mat ? mat->channels : 3;
}

bool mat_is_continuous(const Mat* mat) {
    return mat ? mat->is_continuous : false;
}

// ============================================================================
// 数据访问实现
// ============================================================================

uint8_t* mat_ptr(const Mat* mat, int row, int col, int channel) {
    if (!mat || !mat->data) {
        return NULL;
    }
    
    // 转换为绝对坐标（考虑ROI）
    int abs_row = row + mat->roi.y;
    int abs_col = col + mat->roi.x;
    
    // 检查边界（快速失败）
    if (abs_row < 0 || abs_row >= mat->rows ||
        abs_col < 0 || abs_col >= mat->cols ||
        channel < 0 || channel >= 3) {
        return NULL;
    }
    
    // 计算指针位置：行偏移 + 列偏移 + 通道偏移
    // 这是针对BGR 24位的优化计算
    return mat->data + (abs_row * mat->step) + (abs_col * 3) + channel;
}

uint8_t mat_at(const Mat* mat, int row, int col, int channel) {
    uint8_t* ptr = mat_ptr(mat, row, col, channel);
    return ptr ? *ptr : 0;
}

void mat_set(Mat* mat, int row, int col, int channel, uint8_t value) {
    uint8_t* ptr = mat_ptr(mat, row, col, channel);
    if (ptr) {
        *ptr = value;
    }
    // 如果ptr为NULL（越界），静默忽略
}

uint8_t* mat_row_ptr(Mat* mat, int row) {
    if (!mat || !mat->data || row < 0 || row >= mat->rows) {
        return NULL;
    }
    
    // 考虑ROI
    int abs_row = row + mat->roi.y;
    if (abs_row >= mat->rows) {
        return NULL;
    }
    
    // 返回行起始指针
    return mat->data + (abs_row * mat->step) + (mat->roi.x * 3);
}

// ============================================================================
// ROI操作实现
// ============================================================================

Mat* mat_set_roi(Mat* mat, int x, int y, int width, int height) {
    if (!mat) return NULL;
    
    // 1. 验证ROI参数
    if (x < 0 || y < 0 || 
        x + width > mat->cols || 
        y + height > mat->rows ||
        width <= 0 || height <= 0) {
        return NULL;
    }
    
    // 2. 创建新Mat结构（浅拷贝）
    Mat* roi_mat = (Mat*)malloc(sizeof(struct MatInternal));
    if (!roi_mat) return NULL;
    
    // 3. 复制原Mat的所有内容
    memcpy(roi_mat, mat, sizeof(struct MatInternal));
    
    // 4. 更新ROI信息（相对于原图）
    roi_mat->roi.x = x;
    roi_mat->roi.y = y;
    roi_mat->roi.width = width;
    roi_mat->roi.height = height;
    
    // 5. 标记为子矩阵
    roi_mat->is_submat = true;
    
    // 6. 调整实际的行列数
    roi_mat->rows = height;
    roi_mat->cols = width;
    
    // 7. 调整数据指针（指向ROI起始位置）
    // 注意：这里没有复制数据，只是调整指针！
    roi_mat->data = mat->data + (y * mat->step) + (x * 3);
    
    // 8. 增加引用计数（共享数据）
    if (roi_mat->refcount) {
        (*(roi_mat->refcount))++;
    }
    
    // 9. 子矩阵不拥有数据所有权
    roi_mat->owns_data = false;
    
    return roi_mat;
}

bool mat_get_roi(const Mat* mat, int* x, int* y, int* width, int* height) {
    if (!mat) return false;
    
    if (x) *x = mat->roi.x;
    if (y) *y = mat->roi.y;
    if (width) *width = mat->roi.width;
    if (height) *height = mat->roi.height;
    
    return true;
}

// ============================================================================
// 转换接口实现
// ============================================================================

Mat* mat_to_grayscale(const Mat* src) {
    if (!src || src->channels != 3) {
        return NULL;
    }
    
    // 1. 创建目标Mat（标记为灰度类型）
    Mat* gray = mat_create(src->rows, src->cols, MAT_TYPE_GRAY8);
    if (!gray) {
        return NULL;
    }
    
    // 2. 灰度转换算法
    // 标准公式：Gray = 0.114*B + 0.587*G + 0.299*R
    // 使用整数运算避免浮点开销，同时保持精度
    
    const uint8_t* src_data = src->data;
    uint8_t* dst_data = gray->data;
    
    for (int y = 0; y < src->rows; y++) {
        const uint8_t* src_row = src_data + (y * src->step);
        uint8_t* dst_row = dst_data + (y * gray->step);
        
        for (int x = 0; x < src->cols; x++) {
            // 获取BGR值
            int b = src_row[x * 3 + 0];
            int g = src_row[x * 3 + 1];
            int r = src_row[x * 3 + 2];
            
            // 灰度转换（使用整数运算，避免浮点）
            // 0.114*B = (29*B)/255 ≈ 0.1137
            // 0.587*G = (150*G)/255 ≈ 0.5882
            // 0.299*R = (76*R)/255 ≈ 0.2980
            // 总和 ≈ 1.000，足够精确
            int gray_value = (29 * b + 150 * g + 76 * r) / 255;
            
            // 限制在0-255范围内（虽然公式不会越界，但安全第一）
            if (gray_value > 255) gray_value = 255;
            if (gray_value < 0) gray_value = 0;
            
            // 设置三个通道为相同的灰度值（内部仍是BGR存储）
            dst_row[x * 3 + 0] = (uint8_t)gray_value; // B
            dst_row[x * 3 + 1] = (uint8_t)gray_value; // G
            dst_row[x * 3 + 2] = (uint8_t)gray_value; // R
        }
    }
    
    return gray;
}

Mat* mat_bgr_to_rgb(const Mat* src) {
    if (!src || src->channels != 3) {
        return NULL;
    }
    
    // 1. 创建目标Mat（标记为RGB类型）
    Mat* rgb = mat_create(src->rows, src->cols, MAT_TYPE_RGB24);
    if (!rgb) {
        return NULL;
    }
    
    // 2. 通道重排：BGR -> RGB
    const uint8_t* src_data = src->data;
    uint8_t* dst_data = rgb->data;
    
    for (int y = 0; y < src->rows; y++) {
        const uint8_t* src_row = src_data + (y * src->step);
        uint8_t* dst_row = dst_data + (y * rgb->step);
        
        for (int x = 0; x < src->cols; x++) {
            // 读取BGR
            uint8_t b = src_row[x * 3 + 0];
            uint8_t g = src_row[x * 3 + 1];
            uint8_t r = src_row[x * 3 + 2];
            
            // 存储为RGB
            dst_row[x * 3 + 0] = r; // R -> 位置0
            dst_row[x * 3 + 1] = g; // G -> 位置1
            dst_row[x * 3 + 2] = b; // B -> 位置2
        }
    }
    
    return rgb;
}