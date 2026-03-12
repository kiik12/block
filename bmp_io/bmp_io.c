/**
 * @file bmp_io.c
 * @brief BMP文件读写实现（24位BMP专精版）
 * 
 * 实现要点：
 * 1. 严格的错误检查
 * 2. 内存安全
 * 3. 清晰的错误信息
 * 4. 针对24位BMP优化
 */

#include "bmp_io.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

// ============================================================================
// 内部常量定义
// ============================================================================

#define BMP_SIGNATURE 0x4D42  // "BM"的小端表示
#define BMP_HEADER_SIZE 54    // 24位BMP文件头总大小：14+40=54字节
#define BYTES_PER_PIXEL 3     // 24位 = 3字节/像素
#define BMP_ALIGNMENT 4       // BMP行数据4字节对齐

// ============================================================================
// 内部状态
// ============================================================================

static BmpErrorCode g_last_error = BMP_SUCCESS;
static char g_error_msg[256] = {0};

// ============================================================================
// 内部辅助函数
// ============================================================================

/**
 * @brief 设置错误状态
 */
static void set_error(BmpErrorCode code, const char* msg, ...) {
    g_last_error = code;
    
    if (msg) {
        va_list args;
        va_start(args, msg);
        vsnprintf(g_error_msg, sizeof(g_error_msg), msg, args);
        va_end(args);
    } else {
        g_error_msg[0] = '\0';
    }
}

/**
 * @brief 计算BMP行步长（4字节对齐）
 * 
 * @param width 图像宽度
 * @return size_t 对齐后的行字节数
 */
static size_t calculate_stride(int width) {
    size_t row_bytes = width * BYTES_PER_PIXEL;
    size_t padding = (BMP_ALIGNMENT - (row_bytes % BMP_ALIGNMENT)) % BMP_ALIGNMENT;
    return row_bytes + padding;
}

/**
 * @brief 验证BMP文件头
 * 
 * @param file_header 文件头
 * @param info_header 信息头
 * @return bool 验证通过返回true
 */
static bool validate_bmp_headers(const BitmapFileHeader* file_header,
                                const BitmapInfoHeader* info_header) {
    // 1. 检查签名
    if (file_header->bfType != BMP_SIGNATURE) {
        set_error(BMP_ERROR_INVALID_SIGNATURE, 
                 "无效的BMP签名：0x%04X (期望: 0x%04X)", 
                 file_header->bfType, BMP_SIGNATURE);
        return false;
    }
    
    // 2. 检查信息头大小（必须是40或其他已知值）
    if (info_header->biSize != 40 && 
        info_header->biSize != 52 && 
        info_header->biSize != 56 && 
        info_header->biSize != 108 && 
        info_header->biSize != 124) {
        set_error(BMP_ERROR_UNSUPPORTED_FORMAT,
                 "不支持的DIB头大小：%u 字节", info_header->biSize);
        return false;
    }
    
    // 3. 检查颜色平面数（必须为1）
    if (info_header->biPlanes != 1) {
        set_error(BMP_ERROR_UNSUPPORTED_FORMAT,
                 "不支持的平面数：%u (必须为1)", info_header->biPlanes);
        return false;
    }
    
    // 4. 检查位深度（目前只支持24位）
    if (info_header->biBitCount != 24) {
        set_error(BMP_ERROR_UNSUPPORTED_FORMAT,
                 "不支持的位深度：%u 位/像素 (仅支持24位)", 
                 info_header->biBitCount);
        return false;
    }
    
    // 5. 检查压缩类型（目前只支持不压缩）
    if (info_header->biCompression != 0) {  // BI_RGB = 0
        set_error(BMP_ERROR_UNSUPPORTED_COMPRESSION,
                 "不支持的压缩类型：%u (仅支持不压缩)", 
                 info_header->biCompression);
        return false;
    }
    
    // 6. 检查图像尺寸
    if (info_header->biWidth <= 0) {
        set_error(BMP_ERROR_INVALID_PARAM, "无效的图像宽度：%d", info_header->biWidth);
        return false;
    }
    
    if (info_header->biHeight == 0) {
        set_error(BMP_ERROR_INVALID_PARAM, "无效的图像高度：0");
        return false;
    }
    
    return true;
}

/**
 * @brief 从文件读取头信息（通用读取函数）
 */
static bool read_headers(FILE* file, 
                        BitmapFileHeader* file_header,
                        BitmapInfoHeader* info_header) {
    // 1. 读取文件头（14字节）
    if (fread(file_header, sizeof(BitmapFileHeader), 1, file) != 1) {
        set_error(BMP_ERROR_FILE_READ, "读取文件头失败");
        return false;
    }
    
    // 2. 读取信息头（至少40字节）
    if (fread(info_header, sizeof(BitmapInfoHeader), 1, file) != 1) {
        set_error(BMP_ERROR_FILE_READ, "读取信息头失败");
        return false;
    }
    
    // 3. 如果信息头大小 > 40，需要跳过额外字段
    if (info_header->biSize > sizeof(BitmapInfoHeader)) {
        size_t extra_bytes = info_header->biSize - sizeof(BitmapInfoHeader);
        if (fseek(file, extra_bytes, SEEK_CUR) != 0) {
            set_error(BMP_ERROR_FILE_READ, "跳过额外DIB头字段失败");
            return false;
        }
    }
    
    return true;
}

/**
 * @brief 读取像素数据到Mat（24位BMP专用）
 */
static Mat* read_pixel_data_24bit(FILE* file,
                                 const BitmapFileHeader* file_header,
                                 const BitmapInfoHeader* info_header) {
    int width = info_header->biWidth;
    int height = abs(info_header->biHeight);  // 取绝对值
    int is_top_down = (info_header->biHeight < 0);  // 高度为负表示从上到下存储
    
    // 1. 计算步长（BMP有4字节填充）
    size_t bmp_stride = calculate_stride(width);
    size_t mat_stride = width * BYTES_PER_PIXEL;  // Mat内部无填充
    
    // 2. 移动到像素数据开始位置
    if (fseek(file, file_header->bfOffBits, SEEK_SET) != 0) {
        set_error(BMP_ERROR_FILE_READ, "定位到像素数据失败");
        return NULL;
    }
    
    // 3. 分配临时缓冲区（用于读取带填充的数据）
    uint8_t* bmp_row_buffer = (uint8_t*)malloc(bmp_stride);
    if (!bmp_row_buffer) {
        set_error(BMP_ERROR_OUT_OF_MEMORY, "分配行缓冲区失败");
        return NULL;
    }
    
    // 4. 创建Mat（内部无填充的连续内存）
    Mat* image = mat_create(height, width, MAT_TYPE_BGR24);
    if (!image) {
        free(bmp_row_buffer);
        set_error(BMP_ERROR_OUT_OF_MEMORY, "创建Mat失败");
        return NULL;
    }
    
    // 5. 读取像素数据
    for (int y = 0; y < height; y++) {
        // 读取一行BMP数据（带填充）
        if (fread(bmp_row_buffer, 1, bmp_stride, file) != bmp_stride) {
            set_error(BMP_ERROR_FILE_READ, "读取第%d行像素数据失败", y);
            free(bmp_row_buffer);
            mat_release(&image);
            return NULL;
        }
        
        // 确定目标行位置（处理从上到下或从下到上的存储顺序）
        int target_y;
        if (is_top_down) {
            // 从上到下：直接对应
            target_y = y;
        } else {
            // 从下到上：需要翻转
            target_y = height - 1 - y;
        }

        // 获取Mat中的行指针
        uint8_t* mat_row = mat_row_ptr(image, target_y);
        if (!mat_row) {
            free(bmp_row_buffer);
            mat_release(&image);
            return NULL;
        }
        
        // 复制数据（去除填充）
        memcpy(mat_row, bmp_row_buffer, mat_stride);
    }
    
    free(bmp_row_buffer);
    return image;
}

// ============================================================================
// 公共接口实现
// ============================================================================

Mat* bmp_read(const char* filename, BmpErrorCode* error_code) {
    // 初始化错误状态
    set_error(BMP_SUCCESS, NULL);
    
    // 1. 参数检查
    if (!filename || filename[0] == '\0') {
        set_error(BMP_ERROR_INVALID_PARAM, "文件名无效");
        if (error_code) *error_code = g_last_error;
        return NULL;
    }
    
    // 2. 打开文件
    FILE* file = fopen(filename, "rb");
    if (!file) {
        set_error(BMP_ERROR_FILE_OPEN, "无法打开文件：%s (%s)", 
                 filename, strerror(errno));
        if (error_code) *error_code = g_last_error;
        return NULL;
    }
    
    // 3. 读取头信息
    BitmapFileHeader file_header;
    BitmapInfoHeader info_header;
    
    if (!read_headers(file, &file_header, &info_header)) {
        fclose(file);
        if (error_code) *error_code = g_last_error;
        return NULL;
    }
    
    // 4. 验证头信息
    if (!validate_bmp_headers(&file_header, &info_header)) {
        fclose(file);
        if (error_code) *error_code = g_last_error;
        return NULL;
    }
    
    // 5. 读取像素数据（目前只实现24位）
    Mat* image = NULL;
    if (info_header.biBitCount == 24) {
        image = read_pixel_data_24bit(file, &file_header, &info_header);
    } else {
        // 这里可以扩展支持其他位深度
        set_error(BMP_ERROR_UNSUPPORTED_FORMAT,
                 "不支持的位深度：%u位/像素", info_header.biBitCount);
    }
    
    // 6. 清理并返回
    fclose(file);
    
    if (error_code) *error_code = image ? BMP_SUCCESS : g_last_error;
    return image;
}

bool bmp_write(const char* filename, const Mat* image, BmpErrorCode* error_code) {
    // 初始化错误状态
    set_error(BMP_SUCCESS, NULL);
    
    // 1. 参数检查
    if (!filename || filename[0] == '\0') {
        set_error(BMP_ERROR_INVALID_PARAM, "文件名无效");
        if (error_code) *error_code = g_last_error;
        return false;
    }
    
    if (!image) {
        set_error(BMP_ERROR_INVALID_PARAM, "图像矩阵为NULL");
        if (error_code) *error_code = g_last_error;
        return false;
    }
    
    // 2. 检查图像格式（必须是BGR24）
    if (mat_channels(image) != 3 || mat_depth(image) != MAT_DEPTH_8U) {
        set_error(BMP_ERROR_UNSUPPORTED_FORMAT,
                 "仅支持8位3通道(BGR)图像");
        if (error_code) *error_code = g_last_error;
        return false;
    }
    
    int width = mat_cols(image);
    int height = mat_rows(image);
    
    // 3. 计算BMP相关参数
    size_t bmp_stride = calculate_stride(width);  // BMP行步长（有填充）
    size_t mat_stride = width * 3;                // Mat行步长（无填充）
    uint32_t image_size = height * bmp_stride;    // 像素数据总大小
    uint32_t file_size = BMP_HEADER_SIZE + image_size;  // 整个文件大小
    
    // 4. 准备BMP头信息
    BitmapFileHeader file_header = {
        .bfType = BMP_SIGNATURE,
        .bfSize = file_size,
        .bfReserved1 = 0,
        .bfReserved2 = 0,
        .bfOffBits = BMP_HEADER_SIZE  // 头之后就是像素数据
    };
    
    BitmapInfoHeader info_header = {
        .biSize = sizeof(BitmapInfoHeader),
        .biWidth = width,
        .biHeight = height,  // 正数表示从下倒上（与Mat相反）
        .biPlanes = 1,
        .biBitCount = 24,    // 24位/像素
        .biCompression = 0,  // 不压缩
        .biSizeImage = image_size,
        .biXPelsPerMeter = 0,  // 默认分辨率
        .biYPelsPerMeter = 0,
        .biClrUsed = 0,       // 使用所有颜色
        .biClrImportant = 0
    };
    
    // 5. 打开文件
    FILE* file = fopen(filename, "wb");
    if (!file) {
        set_error(BMP_ERROR_FILE_OPEN, "无法创建文件：%s (%s)", 
                 filename, strerror(errno));
        if (error_code) *error_code = g_last_error;
        return false;
    }
    
    // 6. 写入头信息
    if (fwrite(&file_header, sizeof(BitmapFileHeader), 1, file) != 1 ||
        fwrite(&info_header, sizeof(BitmapInfoHeader), 1, file) != 1) {
        set_error(BMP_ERROR_FILE_WRITE, "写入文件头失败");
        fclose(file);
        if (error_code) *error_code = g_last_error;
        return false;
    }
    
    // 7. 写入像素数据
    uint8_t padding[4] = {0};  // 填充字节（全0）
    size_t padding_size = bmp_stride - mat_stride;
    
    for (int y = 0; y < height; y++) {

        int source_y = height - 1 - y;  // 翻转Y坐标
    
        // 获取Mat中的行数据
        uint8_t* mat_row = mat_row_ptr((Mat*)image, source_y);

        if (!mat_row) {
            set_error(BMP_ERROR_INTERNAL, "获取第%d行数据失败", y);
            fclose(file);
            if (error_code) *error_code = g_last_error;
            return false;
        }
        
        // 写入像素数据（无填充部分）
        if (fwrite(mat_row, 1, mat_stride, file) != mat_stride) {
            set_error(BMP_ERROR_FILE_WRITE, "写入第%d行像素数据失败", y);
            fclose(file);
            if (error_code) *error_code = g_last_error;
            return false;
        }
        
        // 写入填充字节（如果需要）
        if (padding_size > 0 && fwrite(padding, 1, padding_size, file) != padding_size) {
            set_error(BMP_ERROR_FILE_WRITE, "写入第%d行填充数据失败", y);
            fclose(file);
            if (error_code) *error_code = g_last_error;
            return false;
        }
    }
    
    // 8. 检查写入是否成功
    if (fflush(file) != 0) {
        set_error(BMP_ERROR_FILE_WRITE, "刷新文件缓冲区失败");
        fclose(file);
        if (error_code) *error_code = g_last_error;
        return false;
    }
    
    // 9. 成功
    fclose(file);
    if (error_code) *error_code = BMP_SUCCESS;
    return true;
}

const char* bmp_get_error_string(void) {
    static const char* error_strings[] = {
        [BMP_SUCCESS] = "成功",
        [BMP_ERROR_FILE_OPEN] = "文件打开失败",
        [BMP_ERROR_FILE_READ] = "文件读取失败",
        [BMP_ERROR_FILE_WRITE] = "文件写入失败",
        [BMP_ERROR_INVALID_SIGNATURE] = "无效的BMP文件签名",
        [BMP_ERROR_UNSUPPORTED_FORMAT] = "不支持的BMP格式",
        [BMP_ERROR_UNSUPPORTED_COMPRESSION] = "不支持的压缩格式",
        [BMP_ERROR_OUT_OF_MEMORY] = "内存不足",
        [BMP_ERROR_INVALID_PARAM] = "参数无效",
        [BMP_ERROR_INTERNAL] = "内部错误"
    };
    
    if (g_last_error >= 0 && g_last_error < sizeof(error_strings)/sizeof(error_strings[0])) {
        // 如果有详细错误信息，返回详细版
        if (g_error_msg[0] != '\0') {
            static char full_msg[512];
            snprintf(full_msg, sizeof(full_msg), "%s: %s", 
                    error_strings[g_last_error], g_error_msg);
            return full_msg;
        }
        // 否则返回基础版
        return error_strings[g_last_error];
    }
    
    return "未知错误";
}