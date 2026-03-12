/**
 * @file morphology.c
 * @brief 形态学操作实现
 * 
 * 支持BMP 24位图像的形态学操作
 */

#include "morphology.h"
#include "../../mat/bmp_core.h"
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// 内部辅助函数
// ============================================================================

/**
 * @brief 获取像素值（带边界处理）
 */
static uint8_t get_pixel_safe(const Mat* mat, int row, int col, int channel) {
    int rows = mat_rows(mat);
    int cols = mat_cols(mat);
    
    if (row < 0 || row >= rows || col < 0 || col >= cols) {
        return 0; // 边界外返回0（适合二值化图像）
    }
    
    return mat_at(mat, row, col, channel);
}

/**
 * @brief 转换为灰度图（用于形态学操作）
 */
static Mat* to_grayscale_for_morph(const Mat* src) {
    if (!src) return NULL;
    
    int rows = mat_rows(src);
    int cols = mat_cols(src);
    int channels = mat_channels(src);
    
    Mat* gray = mat_create(rows, cols, MAT_TYPE_GRAY8);
    if (!gray) return NULL;
    
    for (int y = 0; y < rows; y++) {
        const uint8_t* src_row = mat_row_ptr((Mat*)src, y);
        uint8_t* gray_row = mat_row_ptr(gray, y);
        
        for (int x = 0; x < cols; x++) {
            int b = src_row[x * channels + 0];
            int g = src_row[x * channels + 1];
            int r = src_row[x * channels + 2];
            int gray_val = (29 * b + 150 * g + 76 * r) / 255;
            
            gray_row[x * 3 + 0] = (uint8_t)gray_val;
            gray_row[x * 3 + 1] = (uint8_t)gray_val;
            gray_row[x * 3 + 2] = (uint8_t)gray_val;
        }
    }
    
    return gray;
}

// ============================================================================
// 腐蚀（Erosion）
// ============================================================================

Mat* bmp_erode(Mat* src, Mat* dst, int kernel_size) {
    if (!src || kernel_size <= 0 || kernel_size % 2 == 0) {
        return NULL;
    }
    
    int rows = mat_rows(src);
    int cols = mat_cols(src);
    MatType public_type = mat_type(src);
    
    if (!dst) {
        dst = mat_create(rows, cols, public_type);
        if (!dst) return NULL;
    }
    
    // 转换为灰度图
    Mat* gray = to_grayscale_for_morph(src);
    if (!gray) return NULL;
    
    int half = kernel_size / 2;
    
    for (int y = 0; y < rows; y++) {
        uint8_t* dst_row = mat_row_ptr(dst, y);
        
        for (int x = 0; x < cols; x++) {
            uint8_t min_val = 255;
            
            // 在结构元素内找最小值
            for (int ky = -half; ky <= half; ky++) {
                for (int kx = -half; kx <= half; kx++) {
                    uint8_t pixel = get_pixel_safe(gray, y + ky, x + kx, 0);
                    if (pixel < min_val) {
                        min_val = pixel;
                    }
                }
            }
            
            dst_row[x * 3 + 0] = min_val;
            dst_row[x * 3 + 1] = min_val;
            dst_row[x * 3 + 2] = min_val;
        }
    }
    
    mat_release(&gray);
    return dst;
}

// ============================================================================
// 膨胀（Dilation）
// ============================================================================

Mat* bmp_dilate(Mat* src, Mat* dst, int kernel_size) {
    if (!src || kernel_size <= 0 || kernel_size % 2 == 0) {
        return NULL;
    }
    
    int rows = mat_rows(src);
    int cols = mat_cols(src);
    MatType public_type = mat_type(src);
    
    if (!dst) {
        dst = mat_create(rows, cols, public_type);
        if (!dst) return NULL;
    }
    
    // 转换为灰度图
    Mat* gray = to_grayscale_for_morph(src);
    if (!gray) return NULL;
    
    int half = kernel_size / 2;
    
    for (int y = 0; y < rows; y++) {
        uint8_t* dst_row = mat_row_ptr(dst, y);
        
        for (int x = 0; x < cols; x++) {
            uint8_t max_val = 0;
            
            // 在结构元素内找最大值
            for (int ky = -half; ky <= half; ky++) {
                for (int kx = -half; kx <= half; kx++) {
                    uint8_t pixel = get_pixel_safe(gray, y + ky, x + kx, 0);
                    if (pixel > max_val) {
                        max_val = pixel;
                    }
                }
            }
            
            dst_row[x * 3 + 0] = max_val;
            dst_row[x * 3 + 1] = max_val;
            dst_row[x * 3 + 2] = max_val;
        }
    }
    
    mat_release(&gray);
    return dst;
}

// ============================================================================
// 开运算（Opening = Erosion + Dilation）
// ============================================================================

Mat* bmp_morphology_open(Mat* src, Mat* dst, int kernel_size) {
    if (!src) return NULL;
    
    // 先腐蚀后膨胀
    Mat* temp = bmp_erode(src, NULL, kernel_size);
    if (!temp) return NULL;
    
    Mat* result = bmp_dilate(temp, dst, kernel_size);
    mat_release(&temp);
    
    return result;
}

// ============================================================================
// 闭运算（Closing = Dilation + Erosion）
// ============================================================================

Mat* bmp_morphology_close(Mat* src, Mat* dst, int kernel_size) {
    if (!src) return NULL;
    
    // 先膨胀后腐蚀
    Mat* temp = bmp_dilate(src, NULL, kernel_size);
    if (!temp) return NULL;
    
    Mat* result = bmp_erode(temp, dst, kernel_size);
    mat_release(&temp);
    
    return result;
}

// ============================================================================
// 形态学梯度（Morphological Gradient）
// ============================================================================

Mat* bmp_morphology_gradient(Mat* src, Mat* dst, int kernel_size) {
    if (!src) return NULL;
    
    int rows = mat_rows(src);
    int cols = mat_cols(src);
    MatType public_type = mat_type(src);
    
    if (!dst) {
        dst = mat_create(rows, cols, public_type);
        if (!dst) return NULL;
    }
    
    // 计算膨胀和腐蚀
    Mat* dilated = bmp_dilate(src, NULL, kernel_size);
    Mat* eroded = bmp_erode(src, NULL, kernel_size);
    
    if (!dilated || !eroded) {
        mat_release(&dilated);
        mat_release(&eroded);
        return NULL;
    }
    
    // 梯度 = 膨胀 - 腐蚀
    for (int y = 0; y < rows; y++) {
        uint8_t* dst_row = mat_row_ptr(dst, y);
        uint8_t* dil_row = mat_row_ptr(dilated, y);
        uint8_t* ero_row = mat_row_ptr(eroded, y);
        
        for (int x = 0; x < cols; x++) {
            int diff = dil_row[x * 3 + 0] - ero_row[x * 3 + 0];
            if (diff < 0) diff = 0;
            if (diff > 255) diff = 255;
            
            uint8_t val = (uint8_t)diff;
            dst_row[x * 3 + 0] = val;
            dst_row[x * 3 + 1] = val;
            dst_row[x * 3 + 2] = val;
        }
    }
    
    mat_release(&dilated);
    mat_release(&eroded);
    
    return dst;
}

// ============================================================================
// 顶帽（Top Hat = 原图 - 开运算）
// ============================================================================

Mat* bmp_morphology_tophat(Mat* src, Mat* dst, int kernel_size) {
    if (!src) return NULL;
    
    int rows = mat_rows(src);
    int cols = mat_cols(src);
    MatType public_type = mat_type(src);
    
    if (!dst) {
        dst = mat_create(rows, cols, public_type);
        if (!dst) return NULL;
    }
    
    // 转换为灰度图
    Mat* gray = to_grayscale_for_morph(src);
    if (!gray) return NULL;
    
    // 开运算
    Mat* opened = bmp_morphology_open(gray, NULL, kernel_size);
    if (!opened) {
        mat_release(&gray);
        return NULL;
    }
    
    // 顶帽 = 原图 - 开运算
    for (int y = 0; y < rows; y++) {
        uint8_t* dst_row = mat_row_ptr(dst, y);
        uint8_t* src_row = mat_row_ptr(gray, y);
        uint8_t* open_row = mat_row_ptr(opened, y);
        
        for (int x = 0; x < cols; x++) {
            int diff = src_row[x * 3 + 0] - open_row[x * 3 + 0];
            if (diff < 0) diff = 0;
            if (diff > 255) diff = 255;
            
            uint8_t val = (uint8_t)diff;
            dst_row[x * 3 + 0] = val;
            dst_row[x * 3 + 1] = val;
            dst_row[x * 3 + 2] = val;
        }
    }
    
    mat_release(&gray);
    mat_release(&opened);
    
    return dst;
}

// ============================================================================
// 黑帽（Black Hat = 闭运算 - 原图）
// ============================================================================

Mat* bmp_morphology_blackhat(Mat* src, Mat* dst, int kernel_size) {
    if (!src) return NULL;
    
    int rows = mat_rows(src);
    int cols = mat_cols(src);
    MatType public_type = mat_type(src);
    
    if (!dst) {
        dst = mat_create(rows, cols, public_type);
        if (!dst) return NULL;
    }
    
    // 转换为灰度图
    Mat* gray = to_grayscale_for_morph(src);
    if (!gray) return NULL;
    
    // 闭运算
    Mat* closed = bmp_morphology_close(gray, NULL, kernel_size);
    if (!closed) {
        mat_release(&gray);
        return NULL;
    }
    
    // 黑帽 = 闭运算 - 原图
    for (int y = 0; y < rows; y++) {
        uint8_t* dst_row = mat_row_ptr(dst, y);
        uint8_t* src_row = mat_row_ptr(gray, y);
        uint8_t* close_row = mat_row_ptr(closed, y);
        
        for (int x = 0; x < cols; x++) {
            int diff = close_row[x * 3 + 0] - src_row[x * 3 + 0];
            if (diff < 0) diff = 0;
            if (diff > 255) diff = 255;
            
            uint8_t val = (uint8_t)diff;
            dst_row[x * 3 + 0] = val;
            dst_row[x * 3 + 1] = val;
            dst_row[x * 3 + 2] = val;
        }
    }
    
    mat_release(&gray);
    mat_release(&closed);
    
    return dst;
}

#ifdef __cplusplus
}
#endif

