/**
 * @file edge.c
 * @brief 边缘检测算法实现
 * 
 * 支持BMP 24位图像的边缘检测操作
 */

#include "edge.h"
#include "../../mat/bmp_core.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// 内部辅助函数
// ============================================================================

/**
 * @brief 获取像素值（带边界检查）
 */
static uint8_t safe_get_pixel(const Mat* mat, int row, int col, int channel) {
    int rows = mat_rows(mat);
    int cols = mat_cols(mat);
    
    if (row < 0) row = 0;
    if (row >= rows) row = rows - 1;
    if (col < 0) col = 0;
    if (col >= cols) col = cols - 1;
    
    return mat_at(mat, row, col, channel);
}

/**
 * @brief 转换为灰度图（用于边缘检测）
 */
static Mat* to_grayscale_for_edge(const Mat* src) {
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
            // 使用标准灰度转换公式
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
// Sobel边缘检测
// ============================================================================

Mat* bmp_sobel_edge(Mat* src, Mat* dst, int direction) {
    if (!src) return NULL;
    
    int rows = mat_rows(src);
    int cols = mat_cols(src);
    MatType public_type = mat_type(src);
    
    if (!dst) {
        dst = mat_create(rows, cols, public_type);
        if (!dst) return NULL;
    }
    
    // 转换为灰度图
    Mat* gray = to_grayscale_for_edge(src);
    if (!gray) return NULL;
    
    // Sobel算子
    int sobel_x[9] = {
        -1, 0, 1,
        -2, 0, 2,
        -1, 0, 1
    };
    
    int sobel_y[9] = {
        -1, -2, -1,
         0,  0,  0,
         1,  2,  1
    };
    
    for (int y = 1; y < rows - 1; y++) {
        uint8_t* dst_row = mat_row_ptr(dst, y);
        
        for (int x = 1; x < cols - 1; x++) {
            int gx = 0, gy = 0;
            
            // 应用Sobel算子
            for (int ky = -1; ky <= 1; ky++) {
                for (int kx = -1; kx <= 1; kx++) {
                    int idx = (ky + 1) * 3 + (kx + 1);
                    uint8_t pixel = safe_get_pixel(gray, y + ky, x + kx, 0);
                    
                    if (direction == 0 || direction == 2) { // X方向或组合
                        gx += sobel_x[idx] * pixel;
                    }
                    if (direction == 1 || direction == 2) { // Y方向或组合
                        gy += sobel_y[idx] * pixel;
                    }
                }
            }
            
            // 计算梯度幅值
            int magnitude;
            if (direction == 0) {
                magnitude = abs(gx);
            } else if (direction == 1) {
                magnitude = abs(gy);
            } else {
                magnitude = (int)sqrtf(gx * gx + gy * gy);
            }
            
            // 限制到0-255
            if (magnitude > 255) magnitude = 255;
            
            uint8_t edge_val = (uint8_t)magnitude;
            
            // 设置到所有通道（保持BGR格式）
            dst_row[x * 3 + 0] = edge_val;
            dst_row[x * 3 + 1] = edge_val;
            dst_row[x * 3 + 2] = edge_val;
        }
    }
    
    mat_release(&gray);
    return dst;
}

// ============================================================================
// Canny边缘检测（简化版）
// ============================================================================

/**
 * @brief 非极大值抑制
 */
static void non_maximum_suppression(const float* gx, const float* gy, 
                                   uint8_t* magnitude, int rows, int cols) {
    for (int y = 1; y < rows - 1; y++) {
        for (int x = 1; x < cols - 1; x++) {
            int idx = y * cols + x;
            float mag = (float)magnitude[idx];
            float angle = atan2f(gy[idx], gx[idx]) * 180.0f / 3.14159265f;
            
            // 将角度规范化到0-180度
            if (angle < 0) angle += 180;
            
            // 确定梯度方向
            int neighbor1_idx, neighbor2_idx;
            if ((angle >= 0 && angle < 22.5) || (angle >= 157.5 && angle <= 180)) {
                // 水平方向
                neighbor1_idx = y * cols + (x - 1);
                neighbor2_idx = y * cols + (x + 1);
            } else if (angle >= 22.5 && angle < 67.5) {
                // 45度方向
                neighbor1_idx = (y - 1) * cols + (x + 1);
                neighbor2_idx = (y + 1) * cols + (x - 1);
            } else if (angle >= 67.5 && angle < 112.5) {
                // 垂直方向
                neighbor1_idx = (y - 1) * cols + x;
                neighbor2_idx = (y + 1) * cols + x;
            } else {
                // 135度方向
                neighbor1_idx = (y - 1) * cols + (x - 1);
                neighbor2_idx = (y + 1) * cols + (x + 1);
            }
            
            // 如果不是局部最大值，则抑制
            if (mag < magnitude[neighbor1_idx] || mag < magnitude[neighbor2_idx]) {
                magnitude[idx] = 0;
            }
        }
    }
}

Mat* bmp_canny_edge(Mat* src, Mat* dst, float low_threshold, float high_threshold) {
    if (!src || low_threshold < 0 || high_threshold < low_threshold) {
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
    Mat* gray = to_grayscale_for_edge(src);
    if (!gray) return NULL;
    
    // 1. 高斯模糊降噪
    Mat* blurred = mat_create(rows, cols, MAT_TYPE_GRAY8);
    if (!blurred) {
        mat_release(&gray);
        return NULL;
    }
    
    // 简单的高斯模糊（3x3）
    float gaussian_kernel[9] = {
        1.0f/16, 2.0f/16, 1.0f/16,
        2.0f/16, 4.0f/16, 2.0f/16,
        1.0f/16, 2.0f/16, 1.0f/16
    };
    
    for (int y = 1; y < rows - 1; y++) {
        uint8_t* dst_row = mat_row_ptr(blurred, y);
        for (int x = 1; x < cols - 1; x++) {
            float sum = 0.0f;
            for (int ky = -1; ky <= 1; ky++) {
                for (int kx = -1; kx <= 1; kx++) {
                    int idx = (ky + 1) * 3 + (kx + 1);
                    sum += gaussian_kernel[idx] * safe_get_pixel(gray, y + ky, x + kx, 0);
                }
            }
            uint8_t val = (uint8_t)(sum + 0.5f);
            dst_row[x * 3 + 0] = val;
            dst_row[x * 3 + 1] = val;
            dst_row[x * 3 + 2] = val;
        }
    }
    
    // 2. 计算梯度（Sobel）
    float* gx = (float*)malloc(rows * cols * sizeof(float));
    float* gy = (float*)malloc(rows * cols * sizeof(float));
    uint8_t* magnitude = (uint8_t*)malloc(rows * cols * sizeof(uint8_t));
    
    if (!gx || !gy || !magnitude) {
        free(gx);
        free(gy);
        free(magnitude);
        mat_release(&gray);
        mat_release(&blurred);
        return NULL;
    }
    
    int sobel_x[9] = {-1, 0, 1, -2, 0, 2, -1, 0, 1};
    int sobel_y[9] = {-1, -2, -1, 0, 0, 0, 1, 2, 1};
    
    for (int y = 1; y < rows - 1; y++) {
        for (int x = 1; x < cols - 1; x++) {
            int idx = y * cols + x;
            float gx_val = 0, gy_val = 0;
            
            for (int ky = -1; ky <= 1; ky++) {
                for (int kx = -1; kx <= 1; kx++) {
                    int k_idx = (ky + 1) * 3 + (kx + 1);
                    uint8_t pixel = safe_get_pixel(blurred, y + ky, x + kx, 0);
                    gx_val += sobel_x[k_idx] * pixel;
                    gy_val += sobel_y[k_idx] * pixel;
                }
            }
            
            gx[idx] = gx_val;
            gy[idx] = gy_val;
            float mag = sqrtf(gx_val * gx_val + gy_val * gy_val);
            magnitude[idx] = (uint8_t)(mag > 255 ? 255 : mag);
        }
    }
    
    // 3. 非极大值抑制
    non_maximum_suppression(gx, gy, magnitude, rows, cols);
    
    // 4. 双阈值和滞后
    for (int y = 0; y < rows; y++) {
        uint8_t* dst_row = mat_row_ptr(dst, y);
        for (int x = 0; x < cols; x++) {
            int idx = y * cols + x;
            uint8_t mag = magnitude[idx];
            uint8_t edge_val = 0;
            
            if (mag >= high_threshold) {
                edge_val = 255; // 强边缘
            } else if (mag >= low_threshold) {
                // 弱边缘：检查周围是否有强边缘
                bool is_edge = false;
                for (int ky = -1; ky <= 1 && !is_edge; ky++) {
                    for (int kx = -1; kx <= 1; kx++) {
                        int n_idx = (y + ky) * cols + (x + kx);
                        if (n_idx >= 0 && n_idx < rows * cols && magnitude[n_idx] >= high_threshold) {
                            is_edge = true;
                            break;
                        }
                    }
                }
                edge_val = is_edge ? 255 : 0;
            }
            
            dst_row[x * 3 + 0] = edge_val;
            dst_row[x * 3 + 1] = edge_val;
            dst_row[x * 3 + 2] = edge_val;
        }
    }
    
    free(gx);
    free(gy);
    free(magnitude);
    mat_release(&gray);
    mat_release(&blurred);
    
    return dst;
}

// ============================================================================
// Laplacian边缘检测
// ============================================================================

Mat* bmp_laplacian_edge(Mat* src, Mat* dst) {
    if (!src) return NULL;
    
    int rows = mat_rows(src);
    int cols = mat_cols(src);
    MatType public_type = mat_type(src);
    
    if (!dst) {
        dst = mat_create(rows, cols, public_type);
        if (!dst) return NULL;
    }
    
    // 转换为灰度图
    Mat* gray = to_grayscale_for_edge(src);
    if (!gray) return NULL;
    
    // Laplacian算子
    int laplacian[9] = {
        0, -1, 0,
        -1, 4, -1,
        0, -1, 0
    };
    
    for (int y = 1; y < rows - 1; y++) {
        uint8_t* dst_row = mat_row_ptr(dst, y);
        
        for (int x = 1; x < cols - 1; x++) {
            int sum = 0;
            
            for (int ky = -1; ky <= 1; ky++) {
                for (int kx = -1; kx <= 1; kx++) {
                    int idx = (ky + 1) * 3 + (kx + 1);
                    uint8_t pixel = safe_get_pixel(gray, y + ky, x + kx, 0);
                    sum += laplacian[idx] * pixel;
                }
            }
            
            // 取绝对值并限制
            int edge_val = abs(sum);
            if (edge_val > 255) edge_val = 255;
            
            dst_row[x * 3 + 0] = (uint8_t)edge_val;
            dst_row[x * 3 + 1] = (uint8_t)edge_val;
            dst_row[x * 3 + 2] = (uint8_t)edge_val;
        }
    }
    
    mat_release(&gray);
    return dst;
}

#ifdef __cplusplus
}
#endif

