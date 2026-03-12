/**
 * @file bmp_io.h
 * @brief BMP 24位图像文件读写模块（简化版）
 * @note 专注支持：24位未压缩BMP，1位/8位暂不支持但接口预留
 */

#ifndef BMP_IO_H
#define BMP_IO_H

#include "bmp_core.h"

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// BMP结构定义（内存对齐至关重要！）
// ============================================================================

// 使用编译器指令确保1字节对齐（BMP文件要求紧凑排列）
#pragma pack(push, 1)  // 保存当前对齐状态，设置为1字节对齐

/**
 * @struct BitmapFileHeader
 * @brief BMP文件头（固定14字节）
 * 
 * 对应Windows的BITMAPFILEHEADER结构。
 * 注意：BMP文件使用小端字节序。
 */
typedef struct {
    uint16_t bfType;        ///< 文件类型，必须是"BM"（即0x4D42）
    uint32_t bfSize;        ///< 文件总大小（字节）
    uint16_t bfReserved1;   ///< 保留，必须为0
    uint16_t bfReserved2;   ///< 保留，必须为0
    uint32_t bfOffBits;     ///< 像素数据偏移量（从头开始到像素数据的字节数）
} BitmapFileHeader;

/**
 * @struct BitmapInfoHeader
 * @brief BMP信息头（DIB头，至少40字节）
 * 
 * 对应Windows的BITMAPINFOHEADER结构，最常用的DIB头格式。
 */
typedef struct {
    uint32_t biSize;          ///< 本结构体大小（至少40字节）
    int32_t  biWidth;         ///< 图像宽度（像素，正数表示从左到右）
    int32_t  biHeight;        ///< 图像高度（像素，正数表示从下到上）
    uint16_t biPlanes;        ///< 颜色平面数，必须为1
    uint16_t biBitCount;      ///< 每像素位数（1,4,8,16,24,32）
    uint32_t biCompression;   ///< 压缩类型（0=不压缩，1=RLE8，2=RLE4，3=BITFIELDS）
    uint32_t biSizeImage;     ///< 像素数据大小（字节），0表示自动计算
    int32_t  biXPelsPerMeter; ///< 水平分辨率（像素/米）
    int32_t  biYPelsPerMeter; ///< 垂直分辨率（像素/米）
    uint32_t biClrUsed;       ///< 调色板中实际使用的颜色数（0表示使用全部）
    uint32_t biClrImportant;  ///< 重要颜色数（0表示所有颜色都重要）
} BitmapInfoHeader;

#pragma pack(pop)  // 恢复之前的对齐状态

// ============================================================================
// 错误码定义
// ============================================================================

typedef enum {
    BMP_SUCCESS = 0,           ///< 操作成功
    BMP_ERROR_FILE_OPEN,       ///< 文件打开失败
    BMP_ERROR_FILE_READ,       ///< 文件读取失败
    BMP_ERROR_FILE_WRITE,      ///< 文件写入失败
    BMP_ERROR_INVALID_SIGNATURE, ///< 无效的文件签名（不是"BM"）
    BMP_ERROR_UNSUPPORTED_FORMAT, ///< 不支持的BMP格式
    BMP_ERROR_UNSUPPORTED_COMPRESSION, ///< 不支持的压缩格式
    BMP_ERROR_OUT_OF_MEMORY,   ///< 内存分配失败
    BMP_ERROR_INVALID_PARAM,   ///< 参数无效
    BMP_ERROR_INTERNAL         ///< 内部错误
} BmpErrorCode;

// ============================================================================
// 公共接口
// ============================================================================

/**
 * @brief 从文件读取BMP图像
 * 
 * @param filename 文件路径
 * @param error_code [可选] 返回错误码，传NULL则不返回
 * @return Mat* 成功返回图像矩阵，失败返回NULL
 * 
 * @note 当前仅支持：
 *       1. 24位未压缩BMP (biBitCount=24, biCompression=0)
 *       2. 高度为正数（像素数据从下到上存储）
 */
Mat* bmp_read(const char* filename, BmpErrorCode* error_code);

/**
 * @brief 将图像保存为BMP文件
 * 
 * @param filename 文件路径
 * @param image 图像矩阵（必须是MAT_TYPE_BGR24）
 * @param error_code [可选] 返回错误码
 * @return bool 成功返回true，失败返回false
 * 
 * @note 始终保存为24位未压缩BMP
 *       像素数据从上到下存储（biHeight为正数）
 */
bool bmp_write(const char* filename, const Mat* image, BmpErrorCode* error_code);

/**
 * @brief 获取最后一次操作的错误信息
 * 
 * @return const char* 错误描述字符串
 */
const char* bmp_get_error_string(void);

#ifdef __cplusplus
}
#endif

#endif // BMP_IO_H