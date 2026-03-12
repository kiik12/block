/**
 * @file bmp_core.h
 * @brief BMP 24位图像处理库核心数据结构定义
 * @date 2024
 * 
 * 设计哲学：
 * 1. 对外接口通用化：用户感知到的是通用图像处理接口
 * 2. 内部实现特化：针对BMP 24位(BGR)做深度优化
 * 3. 为扩展预留：数据结构设计考虑未来格式扩展
 * 
 * 此文件定义核心的Mat结构及相关类型，是库的基础。
 */

#ifndef BMP_CORE_H
#define BMP_CORE_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdarg.h>

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// 不透明指针定义（信息隐藏的关键）
// ============================================================================

/**
 * @typedef Mat
 * @brief 图像矩阵的不透明指针
 * 
 * 这是库的关键设计：对外只暴露指针，隐藏内部实现细节。
 * 用户无法直接访问结构体成员，必须通过接口函数操作。
 * 优点：
 * 1. 保持ABI兼容性，内部修改不影响用户代码
 * 2. 强制使用接口函数，保证操作安全性
 * 3. 便于内存管理和引用计数实现
 */
typedef struct MatInternal Mat;

// ============================================================================
// 公开类型定义（用户可见，体现通用性）
// ============================================================================

/**
 * @enum MatType
 * @brief 图像类型枚举（公开接口）
 * 
 * 对外宣称支持的图像类型，体现库的扩展性。
 * 虽然当前仅实现BGR24，但接口设计为通用。
 */
typedef enum {
    MAT_TYPE_GRAY8   = 0,   ///< 8位灰度图（计划支持）
    MAT_TYPE_BGR24   = 1,   ///< 24位BGR（当前实现的核心）
    MAT_TYPE_RGB24   = 2,   ///< 24位RGB（可通过转换实现）
    MAT_TYPE_RGBA32  = 3,   ///< 32位RGBA（预留）
    MAT_TYPE_BGRA32  = 4,   ///< 32位BGRA（预留）
    MAT_TYPE_YUV420  = 5,   ///< YUV420格式（预留）
} MatType;

/**
 * @enum MatDepth
 * @brief 像素深度枚举（公开接口）
 * 
 * 像素数据的位深度，体现库对精度的支持。
 * 当前仅实现8U，但架构支持扩展。
 */
typedef enum {
    MAT_DEPTH_8U  = 0,      ///< 无符号8位（当前实现）
    MAT_DEPTH_16U = 1,      ///< 无符号16位（预留）
    MAT_DEPTH_32F = 2,      ///< 32位浮点（预留）
    MAT_DEPTH_64F = 3,      ///< 64位浮点（预留）
} MatDepth;

/**
 * @enum BorderType
 * @brief 边界处理类型
 * 
 * 图像处理中的边界处理策略，卷积等操作需要。
 */
typedef enum {
    BORDER_CONSTANT    = 0, ///< 使用常量值填充
    BORDER_REPLICATE   = 1, ///< 复制边缘像素
    BORDER_REFLECT     = 2, ///< 镜像反射
    BORDER_WRAP        = 3, ///< 循环填充
} BorderType;

// ============================================================================
// 内存管理接口
// ============================================================================

/**
 * @brief 创建新的图像矩阵
 * 
 * @param rows 图像高度（行数），必须>0
 * @param cols 图像宽度（列数），必须>0
 * @param type 图像类型（虽然内部只支持BGR24，但接口通用）
 * @return Mat* 成功返回新矩阵指针，失败返回NULL
 * 
 * @note 当前实现：内部固定为BGR24，type参数用于记录用户请求
 *       未来扩展：根据type参数分配不同内部结构
 */
Mat* mat_create(int rows, int cols, MatType type);

/**
 * @brief 从BMP 24位原始数据创建矩阵
 * 
 * @param bgr_data BMP的像素数据（BGR顺序，可能包含行填充）
 * @param rows 图像高度
 * @param cols 图像宽度
 * @param stride 原始数据的行步长（字节数），可为0表示cols*3
 * @return Mat* 成功返回新矩阵指针，失败返回NULL
 * 
 * @note 这是库的主要创建方式，针对BMP格式优化
 *       自动处理BMP的行填充对齐（4字节对齐）
 */
Mat* mat_create_from_bgr24(const uint8_t* bgr_data, 
                          int rows, int cols, 
                          size_t stride);

/**
 * @brief 深拷贝矩阵
 * 
 * @param src 源矩阵
 * @return Mat* 新的独立矩阵，失败返回NULL
 * 
 * @note 完全复制数据，新旧矩阵互不影响
 */
Mat* mat_clone(const Mat* src);

/**
 * @brief 释放矩阵（引用计数管理）
 * 
 * @param mat 矩阵指针的地址
 * 
 * @note 采用引用计数，只有计数为0时才真正释放内存
 *       参数是双重指针，确保调用后原指针被置NULL，防止野指针
 */
void mat_release(Mat** mat);

// ============================================================================
// 属性访问接口
// ============================================================================

/**
 * @brief 获取图像行数（高度）
 */
int mat_rows(const Mat* mat);

/**
 * @brief 获取图像列数（宽度）
 */
int mat_cols(const Mat* mat);

/**
 * @brief 获取图像类型（公开类型）
 */
MatType mat_type(const Mat* mat);

/**
 * @brief 获取图像深度（像素位深）
 */
MatDepth mat_depth(const Mat* mat);

/**
 * @brief 获取图像通道数
 * 
 * @note 对BGR24固定返回3，但接口保持通用
 */
int mat_channels(const Mat* mat);

/**
 * @brief 检查矩阵数据是否连续存储
 * 
 * @return true 数据连续，适合向量化操作
 * @return false 数据不连续（如ROI子矩阵）
 */
bool mat_is_continuous(const Mat* mat);

// ============================================================================
// 数据访问接口（安全且高效）
// ============================================================================

/**
 * @brief 获取指向像素数据的指针
 * 
 * @param mat 矩阵指针
 * @param row 行索引（0-based）
 * @param col 列索引（0-based）
 * @param channel 通道索引（0:B, 1:G, 2:R）
 * @return uint8_t* 指向该通道数据的指针，越界返回NULL
 * 
 * @note 这是最底层的访问方式，最快但最不安全
 *       调用者需确保索引在有效范围内
 */
uint8_t* mat_ptr(const Mat* mat, int row, int col, int channel);

/**
 * @brief 安全获取像素值（带边界检查）
 * 
 * @param mat 矩阵指针
 * @param row 行索引
 * @param col 列索引
 * @param channel 通道索引
 * @return uint8_t 像素值，越界返回0
 * 
 * @note 安全但稍慢，适合不频繁访问
 */
uint8_t mat_at(const Mat* mat, int row, int col, int channel);

/**
 * @brief 安全设置像素值（带边界检查）
 * 
 * @param mat 矩阵指针
 * @param row 行索引
 * @param col 列索引
 * @param channel 通道索引
 * @param value 要设置的值
 * 
 * @note 越界操作会被静默忽略
 */
void mat_set(Mat* mat, int row, int col, int channel, uint8_t value);

/**
 * @brief 获取行指针（高效访问整行数据）
 * 
 * @param mat 矩阵指针
 * @param row 行索引
 * @return uint8_t* 指向该行首字节的指针，越界返回NULL
 * 
 * @note 这是推荐的访问方式，平衡了效率和安全性
 */
uint8_t* mat_row_ptr(Mat* mat, int row);

// ============================================================================
// 区域操作（ROI，Region of Interest）
// ============================================================================

/**
 * @brief 设置感兴趣区域（创建共享数据的子矩阵）
 * 
 * @param mat 原矩阵
 * @param x ROI左上角X坐标
 * @param y ROI左上角Y坐标
 * @param width ROI宽度
 * @param height ROI高度
 * @return Mat* 新的子矩阵（共享数据），失败返回NULL
 * 
 * @note 1. 子矩阵与原矩阵共享数据内存，修改相互影响
 *       2. 必须确保ROI在原矩阵范围内
 *       3. 释放子矩阵不影响原矩阵（引用计数管理）
 */
Mat* mat_set_roi(Mat* mat, int x, int y, int width, int height);

/**
 * @brief 获取当前ROI信息
 * 
 * @param mat 矩阵指针
 * @param[out] x ROI的X坐标（可选，传NULL则不获取）
 * @param[out] y ROI的Y坐标（可选）
 * @param[out] width ROI宽度（可选）
 * @param[out] height ROI高度（可选）
 * @return bool 成功获取返回true
 */
bool mat_get_roi(const Mat* mat, int* x, int* y, int* width, int* height);

// ============================================================================
// 转换接口（体现扩展性）
// ============================================================================

/**
 * @brief 转换为灰度图
 * 
 * @param src 源图像（BGR24）
 * @return Mat* 新的灰度图像，失败返回NULL
 * 
 * @note 转换算法：Gray = 0.114*B + 0.587*G + 0.299*R
 *       内部存储仍为BGR格式，但三通道值相同
 *       公开类型标记为MAT_TYPE_GRAY8
 */
Mat* mat_to_grayscale(const Mat* src);

/**
 * @brief BGR转RGB
 * 
 * @param src 源图像（BGR24）
 * @return Mat* 新的RGB图像，失败返回NULL
 * 
 * @note 只是重新排列通道顺序：BGR -> RGB
 */
Mat* mat_bgr_to_rgb(const Mat* src);

#ifdef __cplusplus
}
#endif

#endif // BMP_CORE_H