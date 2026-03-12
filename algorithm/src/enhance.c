#include "enhance.h"
#include <math.h>

// Gamma校正查找表（提高性能）
static uint8_t gamma_lut[256];
static float last_gamma = -1.0f;

// 生成Gamma查找表
static void generate_gamma_lut(float gamma);

Mat* bmp_equalize_hist(Mat* src, Mat* dst) {
    if (!src) return NULL;

    int rows = mat_rows(src);
    int cols = mat_cols(src);
    MatType public_type = mat_type(src);
    
    // 1. 创建目标图像（如果未提供）
    if (!dst) {
        dst = mat_create(rows, cols, public_type);
        if (!dst) return NULL;
    }

    int channels = mat_channels(src);
    
    // 2. 为每个通道独立均衡化（彩色图像）
    for (int ch = 0; ch < channels; ch++) {
        // 计算直方图
        int hist[256] = {0};
        for (int y = 0; y < rows; y++) {
            uint8_t* row = mat_row_ptr(src, y);
            for (int x = 0; x < cols; x++) {
                hist[row[x * channels + ch]]++;
            }
        }
        
        // 计算累积分布函数
        int cdf[256] = {0};
        cdf[0] = hist[0];
        for (int i = 1; i < 256; i++) {
            cdf[i] = cdf[i-1] + hist[i];
        }
        
        // 找到最小非零CDF
        int cdf_min = 0;
        for (int i = 0; i < 256; i++) {
            if (hist[i] > 0) {
                cdf_min = cdf[i];
                break;
            }
        }
        
        // 创建映射表
        uint8_t map[256];
        int total_pixels = rows * cols;
        for (int i = 0; i < 256; i++) {
            if (hist[i] == 0) {
                map[i] = 0;
            } else {
                int value = 255 * (cdf[i] - cdf_min) / (total_pixels - cdf_min);
                map[i] = (uint8_t)(value > 255 ? 255 : (value < 0 ? 0 : value));
            }
        }
        
        // 应用映射
        for (int y = 0; y < rows; y++) {
            uint8_t* src_row = mat_row_ptr(src, y);
            uint8_t* dst_row = mat_row_ptr(dst, y);
            for (int x = 0; x < cols; x++) {
                uint8_t pixel = src_row[x * channels + ch];
                dst_row[x * channels + ch] = map[pixel];
            }
        }
    }
    
    return dst;
}

// 生成Gamma查找表
static void generate_gamma_lut(float gamma) {
    if (fabs(gamma - last_gamma) < 1e-6 && last_gamma > 0) {
        return; // 已缓存
    }
    
    for (int i = 0; i < 256; i++) {
        float normalized = i / 255.0f;
        float corrected = powf(normalized, 1.0f / gamma); // 注意是1/gamma
        gamma_lut[i] = (uint8_t)(corrected * 255 + 0.5f);
    }
    
    last_gamma = gamma;
}

Mat* bmp_gamma_correction(Mat* src, Mat* dst, float gamma) {
    if (!src || gamma <= 0) return NULL;
    
    int rows = mat_rows(src);
    int cols = mat_cols(src);
    int channels = mat_channels(src);
    MatType public_type = mat_type(src);
    
    if (!dst) {
        dst = mat_create(rows, cols, public_type);
        if (!dst) return NULL;
    }
    
    // 生成查找表
    generate_gamma_lut(gamma);
    
    // 应用Gamma校正
    for (int y = 0; y < rows; y++) {
        uint8_t* src_row = mat_row_ptr(src, y);
        uint8_t* dst_row = mat_row_ptr(dst, y);
        
        for (int x = 0; x < cols; x++) {
            for (int ch = 0; ch < channels; ch++) {
                int idx = x * channels + ch;
                dst_row[idx] = gamma_lut[src_row[idx]];
            }
        }
    }
    
    return dst;
}

// ============================================================================
// 对比度调整（线性拉伸）
// ============================================================================

Mat* bmp_adjust_contrast(Mat* src, Mat* dst, float contrast) {
    if (!src) return NULL;
    
    int rows = mat_rows(src);
    int cols = mat_cols(src);
    int channels = mat_channels(src);
    MatType public_type = mat_type(src);
    
    if (!dst) {
        dst = mat_create(rows, cols, public_type);
        if (!dst) return NULL;
    }
    
    // 对比度调整公式：output = (input - 128) * contrast + 128
    // contrast > 1 增加对比度，contrast < 1 降低对比度
    for (int y = 0; y < rows; y++) {
        uint8_t* src_row = mat_row_ptr(src, y);
        uint8_t* dst_row = mat_row_ptr(dst, y);
        
        for (int x = 0; x < cols; x++) {
            for (int ch = 0; ch < channels; ch++) {
                int idx = x * channels + ch;
                float pixel = (float)src_row[idx];
                float adjusted = (pixel - 128.0f) * contrast + 128.0f;
                
                if (adjusted > 255.0f) adjusted = 255.0f;
                if (adjusted < 0.0f) adjusted = 0.0f;
                
                dst_row[idx] = (uint8_t)(adjusted + 0.5f);
            }
        }
    }
    
    return dst;
}

// ============================================================================
// 亮度调整
// ============================================================================

Mat* bmp_adjust_brightness(Mat* src, Mat* dst, int brightness) {
    if (!src) return NULL;
    
    int rows = mat_rows(src);
    int cols = mat_cols(src);
    int channels = mat_channels(src);
    MatType public_type = mat_type(src);
    
    if (!dst) {
        dst = mat_create(rows, cols, public_type);
        if (!dst) return NULL;
    }
    
    // 亮度调整：直接加减
    for (int y = 0; y < rows; y++) {
        uint8_t* src_row = mat_row_ptr(src, y);
        uint8_t* dst_row = mat_row_ptr(dst, y);
        
        for (int x = 0; x < cols; x++) {
            for (int ch = 0; ch < channels; ch++) {
                int idx = x * channels + ch;
                int adjusted = src_row[idx] + brightness;
                
                if (adjusted > 255) adjusted = 255;
                if (adjusted < 0) adjusted = 0;
                
                dst_row[idx] = (uint8_t)adjusted;
            }
        }
    }
    
    return dst;
}

// ============================================================================
// 对比度和亮度同时调整
// ============================================================================

Mat* bmp_adjust_contrast_brightness(Mat* src, Mat* dst, float contrast, int brightness) {
    if (!src) return NULL;
    
    int rows = mat_rows(src);
    int cols = mat_cols(src);
    int channels = mat_channels(src);
    MatType public_type = mat_type(src);
    
    if (!dst) {
        dst = mat_create(rows, cols, public_type);
        if (!dst) return NULL;
    }
    
    // 先调整对比度，再调整亮度
    for (int y = 0; y < rows; y++) {
        uint8_t* src_row = mat_row_ptr(src, y);
        uint8_t* dst_row = mat_row_ptr(dst, y);
        
        for (int x = 0; x < cols; x++) {
            for (int ch = 0; ch < channels; ch++) {
                int idx = x * channels + ch;
                float pixel = (float)src_row[idx];
                float adjusted = (pixel - 128.0f) * contrast + 128.0f + brightness;
                
                if (adjusted > 255.0f) adjusted = 255.0f;
                if (adjusted < 0.0f) adjusted = 0.0f;
                
                dst_row[idx] = (uint8_t)(adjusted + 0.5f);
            }
        }
    }
    
    return dst;
}

// ============================================================================
// 对数变换（增强暗部细节）
// ============================================================================

Mat* bmp_log_transform(Mat* src, Mat* dst, float c) {
    if (!src) return NULL;
    
    int rows = mat_rows(src);
    int cols = mat_cols(src);
    int channels = mat_channels(src);
    MatType public_type = mat_type(src);
    
    if (!dst) {
        dst = mat_create(rows, cols, public_type);
        if (!dst) return NULL;
    }
    
    // 对数变换：output = c * log(1 + input)
    // 通常 c = 255 / log(1 + 255)
    if (c <= 0) {
        c = 255.0f / logf(1.0f + 255.0f);
    }
    
    for (int y = 0; y < rows; y++) {
        uint8_t* src_row = mat_row_ptr(src, y);
        uint8_t* dst_row = mat_row_ptr(dst, y);
        
        for (int x = 0; x < cols; x++) {
            for (int ch = 0; ch < channels; ch++) {
                int idx = x * channels + ch;
                float pixel = (float)src_row[idx];
                float transformed = c * logf(1.0f + pixel);
                
                if (transformed > 255.0f) transformed = 255.0f;
                if (transformed < 0.0f) transformed = 0.0f;
                
                dst_row[idx] = (uint8_t)(transformed + 0.5f);
            }
        }
    }
    
    return dst;
}

// ============================================================================
// 幂次变换（Gamma变换的另一种形式）
// ============================================================================

Mat* bmp_power_transform(Mat* src, Mat* dst, float c, float gamma) {
    if (!src || c <= 0 || gamma <= 0) return NULL;
    
    int rows = mat_rows(src);
    int cols = mat_cols(src);
    int channels = mat_channels(src);
    MatType public_type = mat_type(src);
    
    if (!dst) {
        dst = mat_create(rows, cols, public_type);
        if (!dst) return NULL;
    }
    
    // 幂次变换：output = c * (input / 255)^gamma * 255
    for (int y = 0; y < rows; y++) {
        uint8_t* src_row = mat_row_ptr(src, y);
        uint8_t* dst_row = mat_row_ptr(dst, y);
        
        for (int x = 0; x < cols; x++) {
            for (int ch = 0; ch < channels; ch++) {
                int idx = x * channels + ch;
                float normalized = (float)src_row[idx] / 255.0f;
                float transformed = c * powf(normalized, gamma) * 255.0f;
                
                if (transformed > 255.0f) transformed = 255.0f;
                if (transformed < 0.0f) transformed = 0.0f;
                
                dst_row[idx] = (uint8_t)(transformed + 0.5f);
            }
        }
    }
    
    return dst;
}

// ============================================================================
// 分段线性变换（对比度拉伸）
// ============================================================================

Mat* bmp_piecewise_linear_transform(Mat* src, Mat* dst, 
                                    int x1, int y1, int x2, int y2) {
    if (!src || x1 < 0 || x1 > 255 || x2 < 0 || x2 > 255 ||
        y1 < 0 || y1 > 255 || y2 < 0 || y2 > 255 || x1 >= x2) {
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
    
    // 构建查找表（三段线性变换）
    uint8_t lut[256];
    
    // 第一段：[0, x1] -> [0, y1]
    float slope1 = (x1 > 0) ? (float)y1 / x1 : 0;
    for (int i = 0; i <= x1; i++) {
        lut[i] = (uint8_t)(slope1 * i + 0.5f);
        if (lut[i] > 255) lut[i] = 255;
    }
    
    // 第二段：[x1, x2] -> [y1, y2]
    float slope2 = (float)(y2 - y1) / (x2 - x1);
    for (int i = x1 + 1; i <= x2; i++) {
        lut[i] = (uint8_t)(y1 + slope2 * (i - x1) + 0.5f);
        if (lut[i] > 255) lut[i] = 255;
    }
    
    // 第三段：[x2, 255] -> [y2, 255]
    float slope3 = (x2 < 255) ? (float)(255 - y2) / (255 - x2) : 0;
    for (int i = x2 + 1; i <= 255; i++) {
        lut[i] = (uint8_t)(y2 + slope3 * (i - x2) + 0.5f);
        if (lut[i] > 255) lut[i] = 255;
    }
    
    // 应用查找表
    for (int y = 0; y < rows; y++) {
        uint8_t* src_row = mat_row_ptr(src, y);
        uint8_t* dst_row = mat_row_ptr(dst, y);
        
        for (int x = 0; x < cols; x++) {
            for (int ch = 0; ch < channels; ch++) {
                int idx = x * channels + ch;
                dst_row[idx] = lut[src_row[idx]];
            }
        }
    }
    
    return dst;
}

// ============================================================================
// 自适应直方图均衡化（CLAHE - 简化版）
// ============================================================================

Mat* bmp_clahe(Mat* src, Mat* dst, int tile_size, float clip_limit) {
    if (!src || tile_size <= 0 || clip_limit <= 0) return NULL;
    
    int rows = mat_rows(src);
    int cols = mat_cols(src);
    int channels = mat_channels(src);
    MatType public_type = mat_type(src);
    
    if (!dst) {
        dst = mat_create(rows, cols, public_type);
        if (!dst) return NULL;
    }
    
    // 简化版CLAHE：将图像分成多个块，对每块进行直方图均衡化
    int tiles_x = (cols + tile_size - 1) / tile_size;
    int tiles_y = (rows + tile_size - 1) / tile_size;
    
    for (int ch = 0; ch < channels; ch++) {
        // 对每个块进行处理
        for (int ty = 0; ty < tiles_y; ty++) {
            for (int tx = 0; tx < tiles_x; tx++) {
                int start_x = tx * tile_size;
                int start_y = ty * tile_size;
                int end_x = (start_x + tile_size < cols) ? start_x + tile_size : cols;
                int end_y = (start_y + tile_size < rows) ? start_y + tile_size : rows;
                
                // 计算该块的直方图
                int hist[256] = {0};
                int tile_pixels = 0;
                
                for (int y = start_y; y < end_y; y++) {
                    uint8_t* row = mat_row_ptr(src, y);
                    for (int x = start_x; x < end_x; x++) {
                        hist[row[x * channels + ch]]++;
                        tile_pixels++;
                    }
                }
                
                // 应用裁剪限制（简化版）
                int clipped = 0;
                for (int i = 0; i < 256; i++) {
                    int limit = (int)(clip_limit * tile_pixels / 256.0f);
                    if (hist[i] > limit) {
                        clipped += hist[i] - limit;
                        hist[i] = limit;
                    }
                }
                
                // 重新分配裁剪的像素
                int redistribute = clipped / 256;
                for (int i = 0; i < 256; i++) {
                    hist[i] += redistribute;
                }
                
                // 计算CDF
                int cdf[256] = {0};
                cdf[0] = hist[0];
                for (int i = 1; i < 256; i++) {
                    cdf[i] = cdf[i-1] + hist[i];
                }
                
                // 创建映射表
                uint8_t map[256];
                int cdf_min = cdf[0];
                for (int i = 0; i < 256; i++) {
                    if (cdf[i] > 0 && cdf_min == 0) {
                        cdf_min = cdf[i];
                    }
                    if (cdf_min > 0) {
                        int value = 255 * (cdf[i] - cdf_min) / (tile_pixels - cdf_min);
                        map[i] = (uint8_t)(value > 255 ? 255 : (value < 0 ? 0 : value));
                    } else {
                        map[i] = 0;
                    }
                }
                
                // 应用映射
                for (int y = start_y; y < end_y; y++) {
                    uint8_t* src_row = mat_row_ptr(src, y);
                    uint8_t* dst_row = mat_row_ptr(dst, y);
                    for (int x = start_x; x < end_x; x++) {
                        dst_row[x * channels + ch] = map[src_row[x * channels + ch]];
                    }
                }
            }
        }
    }
    
    return dst;
}
