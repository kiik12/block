/**
 * @file transform.c
 * @brief 几何变换实现
 * 
 * 支持BMP 24位图像的几何变换操作
 */

#include "transform.h"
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
 * @brief 双线性插值
 */
static uint8_t bilinear_interpolate(const Mat* mat, float x, float y, int channel) {
    int rows = mat_rows(mat);
    int cols = mat_cols(mat);
    
    int x1 = (int)floorf(x);
    int y1 = (int)floorf(y);
    int x2 = x1 + 1;
    int y2 = y1 + 1;
    
    // 边界检查
    if (x1 < 0) x1 = 0;
    if (x1 >= cols) x1 = cols - 1;
    if (x2 < 0) x2 = 0;
    if (x2 >= cols) x2 = cols - 1;
    if (y1 < 0) y1 = 0;
    if (y1 >= rows) y1 = rows - 1;
    if (y2 < 0) y2 = 0;
    if (y2 >= rows) y2 = rows - 1;
    
    // 获取四个点的像素值
    uint8_t p11 = mat_at(mat, y1, x1, channel);
    uint8_t p12 = mat_at(mat, y2, x1, channel);
    uint8_t p21 = mat_at(mat, y1, x2, channel);
    uint8_t p22 = mat_at(mat, y2, x2, channel);
    
    // 计算权重
    float wx = x - x1;
    float wy = y - y1;
    
    // 双线性插值
    float val = p11 * (1 - wx) * (1 - wy) +
                p21 * wx * (1 - wy) +
                p12 * (1 - wx) * wy +
                p22 * wx * wy;
    
    return (uint8_t)(val + 0.5f);
}

// ============================================================================
// 缩放
// ============================================================================

Mat* bmp_resize(Mat* src, Mat* dst, int new_width, int new_height, int interpolation) {
    if (!src || new_width <= 0 || new_height <= 0) {
        return NULL;
    }
    
    int src_rows = mat_rows(src);
    int src_cols = mat_cols(src);
    int channels = mat_channels(src);
    MatType public_type = mat_type(src);
    
    if (!dst) {
        dst = mat_create(new_height, new_width, public_type);
        if (!dst) return NULL;
    }
    
    float scale_x = (float)src_cols / new_width;
    float scale_y = (float)src_rows / new_height;
    
    for (int y = 0; y < new_height; y++) {
        uint8_t* dst_row = mat_row_ptr(dst, y);
        
        for (int x = 0; x < new_width; x++) {
            // 计算源图像中的坐标
            float src_x = x * scale_x;
            float src_y = y * scale_y;
            
            if (interpolation == 0) {
                // 最近邻插值
                int src_x_int = (int)(src_x + 0.5f);
                int src_y_int = (int)(src_y + 0.5f);
                
                // 边界检查
                if (src_x_int < 0) src_x_int = 0;
                if (src_x_int >= src_cols) src_x_int = src_cols - 1;
                if (src_y_int < 0) src_y_int = 0;
                if (src_y_int >= src_rows) src_y_int = src_rows - 1;
                
                for (int ch = 0; ch < channels; ch++) {
                    dst_row[x * channels + ch] = mat_at(src, src_y_int, src_x_int, ch);
                }
            } else {
                // 双线性插值
                for (int ch = 0; ch < channels; ch++) {
                    dst_row[x * channels + ch] = bilinear_interpolate(src, src_x, src_y, ch);
                }
            }
        }
    }
    
    return dst;
}

// ============================================================================
// 旋转
// ============================================================================

Mat* bmp_rotate(Mat* src, Mat* dst, float angle_degrees, int interpolation) {
    if (!src) return NULL;
    
    int src_rows = mat_rows(src);
    int src_cols = mat_cols(src);
    int channels = mat_channels(src);
    MatType public_type = mat_type(src);
    
    // 计算旋转后的图像尺寸
    float angle_rad = angle_degrees * 3.14159265f / 180.0f;
    float cos_a = cosf(angle_rad);
    float sin_a = sinf(angle_rad);
    
    // 计算新图像的边界
    float corners[4][2];
    corners[0][0] = -src_cols * 0.5f * cos_a + src_rows * 0.5f * sin_a;
    corners[0][1] = -src_cols * 0.5f * sin_a - src_rows * 0.5f * cos_a;
    corners[1][0] = src_cols * 0.5f * cos_a + src_rows * 0.5f * sin_a;
    corners[1][1] = src_cols * 0.5f * sin_a - src_rows * 0.5f * cos_a;
    corners[2][0] = src_cols * 0.5f * cos_a - src_rows * 0.5f * sin_a;
    corners[2][1] = src_cols * 0.5f * sin_a + src_rows * 0.5f * cos_a;
    corners[3][0] = -src_cols * 0.5f * cos_a - src_rows * 0.5f * sin_a;
    corners[3][1] = -src_cols * 0.5f * sin_a + src_rows * 0.5f * cos_a;
    
    float min_x = corners[0][0], max_x = corners[0][0];
    float min_y = corners[0][1], max_y = corners[0][1];
    for (int i = 1; i < 4; i++) {
        if (corners[i][0] < min_x) min_x = corners[i][0];
        if (corners[i][0] > max_x) max_x = corners[i][0];
        if (corners[i][1] < min_y) min_y = corners[i][1];
        if (corners[i][1] > max_y) max_y = corners[i][1];
    }
    
    int new_width = (int)(max_x - min_x + 0.5f);
    int new_height = (int)(max_y - min_y + 0.5f);
    
    if (!dst) {
        dst = mat_create(new_height, new_width, public_type);
        if (!dst) return NULL;
    }
    
    // 旋转中心
    float center_x = src_cols * 0.5f;
    float center_y = src_rows * 0.5f;
    float new_center_x = new_width * 0.5f;
    float new_center_y = new_height * 0.5f;
    
    // 逆旋转矩阵
    float inv_cos_a = cosf(-angle_rad);
    float inv_sin_a = sinf(-angle_rad);
    
    for (int y = 0; y < new_height; y++) {
        uint8_t* dst_row = mat_row_ptr(dst, y);
        
        for (int x = 0; x < new_width; x++) {
            // 相对于新图像中心的坐标
            float dx = x - new_center_x;
            float dy = y - new_center_y;
            
            // 逆旋转到源图像坐标
            float src_x = dx * inv_cos_a - dy * inv_sin_a + center_x;
            float src_y = dx * inv_sin_a + dy * inv_cos_a + center_y;
            
            if (interpolation == 0) {
                // 最近邻插值
                int src_x_int = (int)(src_x + 0.5f);
                int src_y_int = (int)(src_y + 0.5f);
                
                if (src_x_int >= 0 && src_x_int < src_cols &&
                    src_y_int >= 0 && src_y_int < src_rows) {
                    for (int ch = 0; ch < channels; ch++) {
                        dst_row[x * channels + ch] = mat_at(src, src_y_int, src_x_int, ch);
                    }
                } else {
                    // 边界外填充黑色
                    for (int ch = 0; ch < channels; ch++) {
                        dst_row[x * channels + ch] = 0;
                    }
                }
            } else {
                // 双线性插值
                if (src_x >= 0 && src_x < src_cols - 1 &&
                    src_y >= 0 && src_y < src_rows - 1) {
                    for (int ch = 0; ch < channels; ch++) {
                        dst_row[x * channels + ch] = bilinear_interpolate(src, src_x, src_y, ch);
                    }
                } else {
                    // 边界外填充黑色
                    for (int ch = 0; ch < channels; ch++) {
                        dst_row[x * channels + ch] = 0;
                    }
                }
            }
        }
    }
    
    return dst;
}

// ============================================================================
// 平移
// ============================================================================

Mat* bmp_translate(Mat* src, Mat* dst, int dx, int dy, int fill_value) {
    if (!src) return NULL;
    
    int rows = mat_rows(src);
    int cols = mat_cols(src);
    int channels = mat_channels(src);
    MatType public_type = mat_type(src);
    
    if (!dst) {
        dst = mat_create(rows, cols, public_type);
        if (!dst) return NULL;
    }
    
    // 初始化目标图像为填充值
    for (int y = 0; y < rows; y++) {
        uint8_t* dst_row = mat_row_ptr(dst, y);
        for (int x = 0; x < cols; x++) {
            for (int ch = 0; ch < channels; ch++) {
                dst_row[x * channels + ch] = (uint8_t)fill_value;
            }
        }
    }
    
    // 复制平移后的像素
    for (int y = 0; y < rows; y++) {
        int src_y = y - dy;
        if (src_y < 0 || src_y >= rows) continue;
        
        uint8_t* src_row = mat_row_ptr(src, src_y);
        uint8_t* dst_row = mat_row_ptr(dst, y);
        
        for (int x = 0; x < cols; x++) {
            int src_x = x - dx;
            if (src_x >= 0 && src_x < cols) {
                for (int ch = 0; ch < channels; ch++) {
                    dst_row[x * channels + ch] = src_row[src_x * channels + ch];
                }
            }
        }
    }
    
    return dst;
}

// ============================================================================
// 翻转
// ============================================================================

Mat* bmp_flip(Mat* src, Mat* dst, int flip_code) {
    if (!src) return NULL;
    
    int rows = mat_rows(src);
    int cols = mat_cols(src);
    int channels = mat_channels(src);
    MatType public_type = mat_type(src);
    
    if (!dst) {
        dst = mat_create(rows, cols, public_type);
        if (!dst) return NULL;
    }
    
    for (int y = 0; y < rows; y++) {
        int src_y;
        if (flip_code == 0) {
            // 水平翻转
            src_y = y;
        } else if (flip_code == 1) {
            // 垂直翻转
            src_y = rows - 1 - y;
        } else {
            // 水平+垂直翻转
            src_y = rows - 1 - y;
        }
        
        uint8_t* src_row = mat_row_ptr(src, src_y);
        uint8_t* dst_row = mat_row_ptr(dst, y);
        
        for (int x = 0; x < cols; x++) {
            int src_x;
            if (flip_code == 0) {
                // 水平翻转
                src_x = cols - 1 - x;
            } else if (flip_code == 1) {
                // 垂直翻转
                src_x = x;
            } else {
                // 水平+垂直翻转
                src_x = cols - 1 - x;
            }
            
            for (int ch = 0; ch < channels; ch++) {
                dst_row[x * channels + ch] = src_row[src_x * channels + ch];
            }
        }
    }
    
    return dst;
}

#ifdef __cplusplus
}
#endif

