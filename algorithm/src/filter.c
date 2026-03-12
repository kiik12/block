/**
 * @file filter.c
 * @brief 图像滤波算法实现
 * 
 * 支持BMP 24位图像的滤波操作
 */

#include "filter.h"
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
 * @brief 边界处理：获取像素值（带边界处理）
 */
static uint8_t get_pixel_with_border(const Mat* mat, int row, int col, int channel, BorderType border_type) {
    int rows = mat_rows(mat);
    int cols = mat_cols(mat);
    
    // 计算实际坐标
    int actual_row = row;
    int actual_col = col;
    
    // 边界处理
    if (row < 0 || row >= rows || col < 0 || col >= cols) {
        switch (border_type) {
            case BORDER_CONSTANT:
                return 0;
                
            case BORDER_REPLICATE:
                if (row < 0) actual_row = 0;
                else if (row >= rows) actual_row = rows - 1;
                if (col < 0) actual_col = 0;
                else if (col >= cols) actual_col = cols - 1;
                break;
                
            case BORDER_REFLECT:
                if (row < 0) actual_row = -row;
                else if (row >= rows) actual_row = 2 * rows - 2 - row;
                if (col < 0) actual_col = -col;
                else if (col >= cols) actual_col = 2 * cols - 2 - col;
                break;
                
            case BORDER_WRAP:
                actual_row = (row % rows + rows) % rows;
                actual_col = (col % cols + cols) % cols;
                break;
        }
    }
    
    return mat_at(mat, actual_row, actual_col, channel);
}

/**
 * @brief 应用卷积核
 */
static void apply_kernel(const Mat* src, Mat* dst, 
                        const float* kernel, int kernel_size,
                        int channel, BorderType border_type) {
    int rows = mat_rows(src);
    int cols = mat_cols(src);
    int half = kernel_size / 2;
    
    for (int y = 0; y < rows; y++) {
        uint8_t* dst_row = mat_row_ptr(dst, y);
        
        for (int x = 0; x < cols; x++) {
            float sum = 0.0f;
            
            // 卷积运算
            for (int ky = -half; ky <= half; ky++) {
                for (int kx = -half; kx <= half; kx++) {
                    int kernel_idx = (ky + half) * kernel_size + (kx + half);
                    uint8_t pixel = get_pixel_with_border(src, y + ky, x + kx, channel, border_type);
                    sum += kernel[kernel_idx] * pixel;
                }
            }
            
            // 限制到0-255范围
            int value = (int)(sum + 0.5f);
            if (value > 255) value = 255;
            if (value < 0) value = 0;
            
            dst_row[x * 3 + channel] = (uint8_t)value;
        }
    }
}

// ============================================================================
// 均值滤波
// ============================================================================

Mat* bmp_blur(Mat* src, Mat* dst, int kernel_size, BorderType border_type) {
    if (!src || kernel_size <= 0 || kernel_size % 2 == 0) {
        return NULL;
    }
    
    int rows = mat_rows(src);
    int cols = mat_cols(src);
    int channels = mat_channels(src);
    MatType public_type = mat_type(src);
    
    if (!dst) {
        dst = mat_create(rows, cols, public_type);
        if (!dst) return NULL;
    }
    
    // 创建均值核
    float* kernel = (float*)malloc(kernel_size * kernel_size * sizeof(float));
    if (!kernel) return NULL;
    
    float kernel_value = 1.0f / (kernel_size * kernel_size);
    for (int i = 0; i < kernel_size * kernel_size; i++) {
        kernel[i] = kernel_value;
    }
    
    // 对每个通道应用滤波
    for (int ch = 0; ch < channels; ch++) {
        apply_kernel(src, dst, kernel, kernel_size, ch, border_type);
    }
    
    free(kernel);
    return dst;
}

// ============================================================================
// 高斯滤波
// ============================================================================

/**
 * @brief 生成高斯核
 */
static void generate_gaussian_kernel(float* kernel, int size, float sigma) {
    int half = size / 2;
    float sum = 0.0f;
    float two_sigma_sq = 2.0f * sigma * sigma;
    
    for (int y = -half; y <= half; y++) {
        for (int x = -half; x <= half; x++) {
            float r_sq = x * x + y * y;
            float value = expf(-r_sq / two_sigma_sq);
            int idx = (y + half) * size + (x + half);
            kernel[idx] = value;
            sum += value;
        }
    }
    
    // 归一化
    for (int i = 0; i < size * size; i++) {
        kernel[i] /= sum;
    }
}

Mat* bmp_gaussian_blur(Mat* src, Mat* dst, int kernel_size, float sigma, BorderType border_type) {
    if (!src || kernel_size <= 0 || kernel_size % 2 == 0 || sigma <= 0) {
        return NULL;
    }
    
    int rows = mat_rows(src);
    int cols = mat_cols(src);
    int channels = mat_channels(src);
    MatType public_type = mat_type(src);
    
    if (!dst) {
        dst = mat_create(rows, cols, public_type);
        if (!dst) return NULL;
    }
    
    // 生成高斯核
    float* kernel = (float*)malloc(kernel_size * kernel_size * sizeof(float));
    if (!kernel) return NULL;
    
    generate_gaussian_kernel(kernel, kernel_size, sigma);
    
    // 对每个通道应用滤波
    for (int ch = 0; ch < channels; ch++) {
        apply_kernel(src, dst, kernel, kernel_size, ch, border_type);
    }
    
    free(kernel);
    return dst;
}

// ============================================================================
// 中值滤波
// ============================================================================

/**
 * @brief 快速排序辅助函数
 */
static void quick_sort(uint8_t* arr, int left, int right) {
    if (left >= right) return;
    
    int pivot = arr[(left + right) / 2];
    int i = left, j = right;
    
    while (i <= j) {
        while (arr[i] < pivot) i++;
        while (arr[j] > pivot) j--;
        if (i <= j) {
            uint8_t temp = arr[i];
            arr[i] = arr[j];
            arr[j] = temp;
            i++;
            j--;
        }
    }
    
    quick_sort(arr, left, j);
    quick_sort(arr, i, right);
}

Mat* bmp_median_blur(Mat* src, Mat* dst, int kernel_size, BorderType border_type) {
    if (!src || kernel_size <= 0 || kernel_size % 2 == 0) {
        return NULL;
    }
    
    int rows = mat_rows(src);
    int cols = mat_cols(src);
    int channels = mat_channels(src);
    MatType public_type = mat_type(src);
    
    if (!dst) {
        dst = mat_create(rows, cols, public_type);
        if (!dst) return NULL;
    }
    
    int half = kernel_size / 2;
    int kernel_area = kernel_size * kernel_size;
    uint8_t* window = (uint8_t*)malloc(kernel_area * sizeof(uint8_t));
    if (!window) return NULL;
    
    for (int ch = 0; ch < channels; ch++) {
        for (int y = 0; y < rows; y++) {
            uint8_t* dst_row = mat_row_ptr(dst, y);
            
            for (int x = 0; x < cols; x++) {
                // 收集窗口内的像素值
                int idx = 0;
                for (int ky = -half; ky <= half; ky++) {
                    for (int kx = -half; kx <= half; kx++) {
                        window[idx++] = get_pixel_with_border(src, y + ky, x + kx, ch, border_type);
                    }
                }
                
                // 排序并取中值
                quick_sort(window, 0, kernel_area - 1);
                dst_row[x * 3 + ch] = window[kernel_area / 2];
            }
        }
    }
    
    free(window);
    return dst;
}

// ============================================================================
// 锐化滤波
// ============================================================================

Mat* bmp_sharpen(Mat* src, Mat* dst, float strength, BorderType border_type) {
    if (!src || strength < 0) {
        return NULL;
    }
    
    int rows = mat_rows(src);
    int cols = mat_cols(src);
    int channels = mat_channels(src);
    MatType public_type = mat_type(src);
    
    if (!dst) {
        dst = mat_create(rows, cols, public_type);
        if (!dst) return NULL;
    }
    
    // 锐化核（拉普拉斯算子变体）
    float kernel[9] = {
        0.0f, -1.0f, 0.0f,
        -1.0f, 5.0f, -1.0f,
        0.0f, -1.0f, 0.0f
    };
    
    // 根据强度调整中心值
    kernel[4] = 1.0f + 4.0f * strength;
    
    for (int ch = 0; ch < channels; ch++) {
        apply_kernel(src, dst, kernel, 3, ch, border_type);
    }
    
    return dst;
}

#ifdef __cplusplus
}
#endif

