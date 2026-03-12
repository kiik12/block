/**
 * @file image_evaluation.c
 * @brief 图像质量评估算法实现（基于bmp_core.h的Mat结构）
 */

#include "bmp_core.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ============================================================================
// 基础数学函数（内部使用）
// ============================================================================

/**
 * @brief 快速平方根倒数算法（用于性能优化）
 */
static float fast_inv_sqrt(float x) {
    float halfx = 0.5f * x;
    float y = x;
    long i = *(long*)&y;
    i = 0x5f3759df - (i >> 1);
    y = *(float*)&i;
    y = y * (1.5f - (halfx * y * y));
    return y;
}

/**
 * @brief 计算数组的均值和方差
 */
static void compute_mean_variance(const uint8_t* data, int count, 
                                  double* mean, double* variance) {
    double sum = 0, sum_sq = 0;
    
    for (int i = 0; i < count; i++) {
        sum += data[i];
        sum_sq += data[i] * data[i];
    }
    
    *mean = sum / count;
    *variance = (sum_sq / count) - (*mean * *mean);
}

// ============================================================================
// 1. 基础统计指标
// ============================================================================

/**
 * @brief 图像统计信息结构体
 */
typedef struct {
    double min_val;           ///< 最小值
    double max_val;           ///< 最大值
    double mean;              ///< 均值
    double variance;          ///< 方差
    double std_dev;           ///< 标准差
    double dynamic_range;     ///< 动态范围
} ImageStatistics;

/**
 * @brief 计算图像统计信息
 * 
 * @param src 输入图像（Mat结构）
 * @param channel 指定通道(-1表示所有通道)
 * @return ImageStatistics 统计结果
 */
ImageStatistics mat_calculate_statistics(const Mat* src, int channel) {
    ImageStatistics stats = {0};
    
    if (!src) {
        return stats;
    }
    
    uint8_t* data = mat_data(src);
    if (!data) {
        return stats;
    }
    
    int rows = mat_rows(src);
    int cols = mat_cols(src);
    int channels = mat_channels(src);
    size_t step = mat_step(src);
    
    int total_pixels;
    const uint8_t* working_data;
    uint8_t* channel_data = NULL;
    
    if (channel >= 0 && channel < channels) {
        // 单通道分析
        total_pixels = rows * cols;
        channel_data = (uint8_t*)malloc(total_pixels);
        
        // 提取指定通道数据
        for (int y = 0; y < rows; y++) {
            const uint8_t* row = data + y * step;
            for (int x = 0; x < cols; x++) {
                channel_data[y * cols + x] = row[x * 3 + channel];
            }
        }
        working_data = channel_data;
    } else {
        // 所有通道
        total_pixels = rows * cols * channels;
        working_data = data;
    }
    
    // 计算基本统计量
    double sum = 0, sum_sq = 0;
    stats.min_val = 255;
    stats.max_val = 0;
    
    for (int i = 0; i < total_pixels; i++) {
        uint8_t val = working_data[i];
        sum += val;
        sum_sq += val * val;
        
        if (val < stats.min_val) stats.min_val = val;
        if (val > stats.max_val) stats.max_val = val;
    }
    
    stats.mean = sum / total_pixels;
    stats.variance = (sum_sq / total_pixels) - (stats.mean * stats.mean);
    stats.std_dev = sqrt(stats.variance);
    stats.dynamic_range = stats.max_val - stats.min_val;
    
    if (channel_data) {
        free(channel_data);
    }
    
    return stats;
}

// ============================================================================
// 2. 直方图分析
// ============================================================================

/**
 * @brief 直方图结构体
 */
typedef struct {
    int bins[256];            ///< 直方图数据
    double pdf[256];          ///< 概率密度函数
    double cdf[256];          ///< 累积分布函数
    int total_pixels;         ///< 总像素数
    int valid_range_min;      ///< 有效灰度范围最小值
    int valid_range_max;      ///< 有效灰度范围最大值
} Histogram;

/**
 * @brief 计算图像直方图
 * 
 * @param src 输入图像
 * @param channel 指定通道
 * @return Histogram 直方图结果
 */
Histogram mat_calculate_histogram(const Mat* src, int channel) {
    Histogram hist = {0};
    
    if (!src) {
        return hist;
    }
    
    uint8_t* data = mat_data(src);
    if (!data) {
        return hist;
    }
    
    int rows = mat_rows(src);
    int cols = mat_cols(src);
    size_t step = mat_step(src);
    
    // 初始化
    memset(hist.bins, 0, sizeof(hist.bins));
    
    // 统计直方图
    for (int y = 0; y < rows; y++) {
        const uint8_t* row = data + y * step;
        for (int x = 0; x < cols; x++) {
            int idx = row[x * 3 + channel];
            hist.bins[idx]++;
            hist.total_pixels++;
        }
    }
    
    // 计算PDF和CDF，以及有效范围
    hist.valid_range_min = 255;
    hist.valid_range_max = 0;
    
    double cumulative = 0;
    for (int i = 0; i < 256; i++) {
        if (hist.bins[i] > 0) {
            if (i < hist.valid_range_min) hist.valid_range_min = i;
            if (i > hist.valid_range_max) hist.valid_range_max = i;
        }
        
        hist.pdf[i] = (double)hist.bins[i] / hist.total_pixels;
        cumulative += hist.pdf[i];
        hist.cdf[i] = cumulative;
    }
    
    return hist;
}

/**
 * @brief 打印直方图信息
 */
void mat_print_histogram_info(const Histogram* hist) {
    printf("直方图统计:\n");
    printf("  总像素数: %d\n", hist->total_pixels);
    printf("  有效灰度范围: [%d, %d]\n", hist->valid_range_min, hist->valid_range_max);
    
    // 计算峰值
    int peak_value = 0, peak_count = 0;
    for (int i = 0; i < 256; i++) {
        if (hist->bins[i] > peak_count) {
            peak_count = hist->bins[i];
            peak_value = i;
        }
    }
    printf("  峰值: 灰度%d (%d像素, %.2f%%)\n", 
           peak_value, peak_count, 100.0 * peak_count / hist->total_pixels);
}

// ============================================================================
// 3. 质量评估指标
// ============================================================================

/**
 * @brief 质量评估结果结构体
 */
typedef struct {
    // 基础质量指标
    double psnr;              ///< 峰值信噪比
    double ssim;              ///< 结构相似性
    double rmse;              ///< 均方根误差
    double mae;               ///< 平均绝对误差
    
    // 信息量指标
    double entropy;           ///< 信息熵
    double contrast;          ///< 对比度
    double energy;            ///< 能量
    double homogeneity;       ///< 均匀性
    
    // 边缘指标
    double edge_strength;     ///< 边缘强度
    double edge_density;      ///< 边缘密度
    
    // 颜色指标
    double colorfulness;      ///< 色彩丰富度
    
    char quality_level[32];   ///< 质量等级描述
} QualityMetrics;

/**
 * @brief 计算PSNR（峰值信噪比）
 */
double mat_calculate_psnr(const Mat* original, const Mat* processed) {
    if (!original || !processed) {
        return 0;
    }
    
    int rows1 = mat_rows(original);
    int cols1 = mat_cols(original);
    int rows2 = mat_rows(processed);
    int cols2 = mat_cols(processed);
    
    if (rows1 != rows2 || cols1 != cols2) {
        return 0;
    }
    
    uint8_t* data1 = mat_data(original);
    uint8_t* data2 = mat_data(processed);
    int channels = mat_channels(original);
    size_t step1 = mat_step(original);
    size_t step2 = mat_step(processed);
    
    double mse = 0;
    int total_pixels = rows1 * cols1 * channels;
    
    // 计算MSE
    for (int y = 0; y < rows1; y++) {
        const uint8_t* src_row = data1 + y * step1;
        const uint8_t* dst_row = data2 + y * step2;
        
        for (int x = 0; x < cols1 * 3; x++) {
            double diff = src_row[x] - dst_row[x];
            mse += diff * diff;
        }
    }
    
    mse /= total_pixels;
    
    if (mse == 0) return INFINITY;
    
    double max_pixel = 255.0;
    double psnr = 10 * log10((max_pixel * max_pixel) / mse);
    
    return psnr;
}

/**
 * @brief 计算SSIM（结构相似性）
 */
double mat_calculate_ssim(const Mat* img1, const Mat* img2) {
    if (!img1 || !img2) return 0;
    
    int rows1 = mat_rows(img1);
    int cols1 = mat_cols(img1);
    int rows2 = mat_rows(img2);
    int cols2 = mat_cols(img2);
    
    if (rows1 != rows2 || cols1 != cols2) return 0;
    
    uint8_t* data1 = mat_data(img1);
    uint8_t* data2 = mat_data(img2);
    size_t step1 = mat_step(img1);
    size_t step2 = mat_step(img2);
    
    double C1 = 6.5025;   // (0.01*255)^2
    double C2 = 58.5225;  // (0.03*255)^2
    
    double sum_ssim = 0;
    int window_count = 0;
    
    // 使用8x8滑动窗口
    int window_size = 8;
    int step = 4;  // 步长
    
    for (int y = 0; y <= rows1 - window_size; y += step) {
        for (int x = 0; x <= cols1 - window_size; x += step) {
            double mean1 = 0, mean2 = 0;
            double var1 = 0, var2 = 0, cov = 0;
            
            // 计算窗口内统计量
            for (int wy = 0; wy < window_size; wy++) {
                const uint8_t* row1 = data1 + (y + wy) * step1;
                const uint8_t* row2 = data2 + (y + wy) * step2;
                
                for (int wx = 0; wx < window_size; wx++) {
                    // 使用绿色通道（索引1）作为代表
                    uint8_t val1 = row1[(x + wx) * 3 + 1];
                    uint8_t val2 = row2[(x + wx) * 3 + 1];
                    
                    mean1 += val1;
                    mean2 += val2;
                }
            }
            
            int n = window_size * window_size;
            mean1 /= n;
            mean2 /= n;
            
            // 计算方差和协方差
            for (int wy = 0; wy < window_size; wy++) {
                const uint8_t* row1 = data1 + (y + wy) * step1;
                const uint8_t* row2 = data2 + (y + wy) * step2;
                
                for (int wx = 0; wx < window_size; wx++) {
                    uint8_t val1 = row1[(x + wx) * 3 + 1];
                    uint8_t val2 = row2[(x + wx) * 3 + 1];
                    
                    double d1 = val1 - mean1;
                    double d2 = val2 - mean2;
                    
                    var1 += d1 * d1;
                    var2 += d2 * d2;
                    cov += d1 * d2;
                }
            }
            
            var1 /= (n - 1);
            var2 /= (n - 1);
            cov /= (n - 1);
            
            // 计算SSIM
            double ssim = ((2 * mean1 * mean2 + C1) * (2 * cov + C2)) /
                         ((mean1 * mean1 + mean2 * mean2 + C1) * 
                          (var1 + var2 + C2));
            
            sum_ssim += ssim;
            window_count++;
        }
    }
    
    return window_count > 0 ? sum_ssim / window_count : 0;
}

/**
 * @brief 计算信息熵
 */
double mat_calculate_entropy(const Mat* src, int channel) {
    Histogram hist = mat_calculate_histogram(src, channel);
    double entropy = 0;
    
    for (int i = 0; i < 256; i++) {
        if (hist.pdf[i] > 0) {
            entropy -= hist.pdf[i] * log2(hist.pdf[i]);
        }
    }
    
    return entropy;
}

/**
 * @brief 计算对比度（RMS对比度）
 */
double mat_calculate_contrast(const Mat* src, int channel) {
    ImageStatistics stats = mat_calculate_statistics(src, channel);
    return stats.std_dev;
}

/**
 * @brief 计算能量（角二阶矩）
 */
double mat_calculate_energy(const Mat* src, int channel) {
    Histogram hist = mat_calculate_histogram(src, channel);
    double energy = 0;
    
    for (int i = 0; i < 256; i++) {
        energy += hist.pdf[i] * hist.pdf[i];
    }
    
    return energy;
}

/**
 * @brief 计算均匀性
 */
double mat_calculate_homogeneity(const Mat* src, int channel) {
    Histogram hist = mat_calculate_histogram(src, channel);
    double homogeneity = 0;
    
    for (int i = 0; i < 256; i++) {
        homogeneity += hist.pdf[i] / (1 + abs(i - (int)round(hist.cdf[i] * 255)));
    }
    
    return homogeneity;
}

// ============================================================================
// 4. 边缘检测评估
// ============================================================================

/**
 * @brief 简单的Sobel边缘检测（用于评估）
 */
Mat* mat_sobel_edges(const Mat* src) {
    if (!src) return NULL;
    
    int channels = mat_channels(src);
    if (channels != 3) return NULL;
    
    int rows = mat_rows(src);
    int cols = mat_cols(src);
    
    Mat* gray = mat_to_grayscale(src);
    Mat* edges = mat_create(rows, cols, MAT_TYPE_GRAY8);
    
    int sobel_x[3][3] = {{-1, 0, 1}, {-2, 0, 2}, {-1, 0, 1}};
    int sobel_y[3][3] = {{-1, -2, -1}, {0, 0, 0}, {1, 2, 1}};
    
    for (int y = 1; y < rows - 1; y++) {
        for (int x = 1; x < cols - 1; x++) {
            int gx = 0, gy = 0;
            
            for (int ky = -1; ky <= 1; ky++) {
                for (int kx = -1; kx <= 1; kx++) {
                    uint8_t val = mat_at(gray, y + ky, x + kx, 0);
                    gx += val * sobel_x[ky+1][kx+1];
                    gy += val * sobel_y[ky+1][kx+1];
                }
            }
            
            int mag = (int)sqrt(gx*gx + gy*gy);
            if (mag > 255) mag = 255;
            
            mat_set(edges, y, x, 0, mag);
            mat_set(edges, y, x, 1, mag);
            mat_set(edges, y, x, 2, mag);
        }
    }
    
    mat_release(&gray);
    return edges;
}

/**
 * @brief 计算边缘强度
 */
double mat_edge_strength(const Mat* src) {
    Mat* edges = mat_sobel_edges(src);
    if (!edges) return 0;
    
    int rows = mat_rows(edges);
    int cols = mat_cols(edges);
    
    double sum = 0;
    int count = rows * cols;
    
    for (int y = 0; y < rows; y++) {
        for (int x = 0; x < cols; x++) {
            sum += mat_at(edges, y, x, 0);
        }
    }
    
    mat_release(&edges);
    return sum / count;
}

/**
 * @brief 计算边缘密度
 */
double mat_edge_density(const Mat* src, int threshold) {
    Mat* edges = mat_sobel_edges(src);
    if (!edges) return 0;
    
    int rows = mat_rows(edges);
    int cols = mat_cols(edges);
    
    int edge_pixels = 0;
    int total_pixels = rows * cols;
    
    for (int y = 0; y < rows; y++) {
        for (int x = 0; x < cols; x++) {
            if (mat_at(edges, y, x, 0) > threshold) {
                edge_pixels++;
            }
        }
    }
    
    mat_release(&edges);
    return (double)edge_pixels / total_pixels;
}

// ============================================================================
// 5. 色彩评估
// ============================================================================

/**
 * @brief 计算色彩丰富度
 */
double mat_colorfulness(const Mat* src) {
    if (!src) return 0;
    
    int channels = mat_channels(src);
    if (channels != 3) return 0;
    
    int rows = mat_rows(src);
    int cols = mat_cols(src);
    
    double rg_diff = 0, yb_diff = 0;
    int total = rows * cols;
    
    for (int y = 0; y < rows; y++) {
        for (int x = 0; x < cols; x++) {
            int r = mat_at(src, y, x, 2);
            int g = mat_at(src, y, x, 1);
            int b = mat_at(src, y, x, 0);
            
            // 计算RG和YB色度空间
            rg_diff += abs(r - g);
            yb_diff += abs((r + g) / 2 - b);
        }
    }
    
    double mean_rg = rg_diff / total;
    double mean_yb = yb_diff / total;
    
    return sqrt(mean_rg * mean_rg + mean_yb * mean_yb);
}

// ============================================================================
// 6. 综合评估接口
// ============================================================================

/**
 * @brief 综合评估图像质量
 */
QualityMetrics mat_evaluate_quality(const Mat* original, const Mat* processed) {
    QualityMetrics metrics = {0};
    
    if (!processed) return metrics;
    
    int rows = mat_rows(processed);
    int cols = mat_cols(processed);
    int channels = mat_channels(processed);
    
    // 1. 如果有原图，计算质量指标
    if (original) {
        metrics.psnr = mat_calculate_psnr(original, processed);
        metrics.ssim = mat_calculate_ssim(original, processed);
        
        // 计算RMSE和MAE
        uint8_t* data1 = mat_data(original);
        uint8_t* data2 = mat_data(processed);
        size_t step1 = mat_step(original);
        size_t step2 = mat_step(processed);
        
        double mse = 0;
        double mae_sum = 0;
        int total = rows * cols * channels;
        
        // 注意：这里假设数据是连续的，如果不连续需要逐行处理
        if (mat_is_continuous(original) && mat_is_continuous(processed)) {
            for (int i = 0; i < total; i++) {
                double diff = data1[i] - data2[i];
                mse += diff * diff;
                mae_sum += fabs(diff);
            }
        } else {
            // 逐行处理不连续的数据
            for (int y = 0; y < rows; y++) {
                const uint8_t* row1 = data1 + y * step1;
                const uint8_t* row2 = data2 + y * step2;
                for (int x = 0; x < cols * 3; x++) {
                    double diff = row1[x] - row2[x];
                    mse += diff * diff;
                    mae_sum += fabs(diff);
                }
            }
        }
        
        metrics.rmse = sqrt(mse / total);
        metrics.mae = mae_sum / total;
    }
    
    // 2. 信息量指标（使用绿色通道）
    metrics.entropy = mat_calculate_entropy(processed, 1);
    metrics.contrast = mat_calculate_contrast(processed, 1);
    metrics.energy = mat_calculate_energy(processed, 1);
    metrics.homogeneity = mat_calculate_homogeneity(processed, 1);
    
    // 3. 边缘指标
    metrics.edge_strength = mat_edge_strength(processed);
    metrics.edge_density = mat_edge_density(processed, 50);
    
    // 4. 色彩指标
    metrics.colorfulness = mat_colorfulness(processed);
    
    // 5. 质量等级判定
    if (metrics.psnr > 40) {
        strcpy(metrics.quality_level, "Excellent");
    } else if (metrics.psnr > 30) {
        strcpy(metrics.quality_level, "Good");
    } else if (metrics.psnr > 20) {
        strcpy(metrics.quality_level, "Fair");
    } else {
        strcpy(metrics.quality_level, "Poor");
    }
    
    return metrics;
}

/**
 * @brief 打印质量评估报告
 */
void mat_print_quality_report(const QualityMetrics* metrics) {
    printf("\n========== 图像质量评估报告 ==========\n");
    
    printf("\n【基础质量指标】\n");
    printf("  PSNR: %.2f dB\n", metrics->psnr);
    printf("  SSIM: %.4f\n", metrics->ssim);
    printf("  RMSE: %.2f\n", metrics->rmse);
    printf("  MAE: %.2f\n", metrics->mae);
    
    printf("\n【信息量指标】\n");
    printf("  信息熵: %.4f bits/pixel\n", metrics->entropy);
    printf("  对比度: %.2f\n", metrics->contrast);
    printf("  能量: %.6f\n", metrics->energy);
    printf("  均匀性: %.4f\n", metrics->homogeneity);
    
    printf("\n【边缘特征】\n");
    printf("  边缘强度: %.2f\n", metrics->edge_strength);
    printf("  边缘密度: %.2f%%\n", metrics->edge_density * 100);
    
    printf("\n【色彩特征】\n");
    printf("  色彩丰富度: %.2f\n", metrics->colorfulness);
    
    printf("\n【综合评级】\n");
    printf("  质量等级: %s\n", metrics->quality_level);
    
    printf("\n=====================================\n");
}

/**
 * @brief 将评估报告保存到文件
 */
void mat_save_quality_report(const char* filename, const QualityMetrics* metrics) {
    FILE* fp = fopen(filename, "w");
    if (!fp) return;
    
    fprintf(fp, "Image Quality Assessment Report\n");
    fprintf(fp, "===============================\n\n");
    
    fprintf(fp, "PSNR: %.2f dB\n", metrics->psnr);
    fprintf(fp, "SSIM: %.4f\n", metrics->ssim);
    fprintf(fp, "RMSE: %.2f\n", metrics->rmse);
    fprintf(fp, "MAE: %.2f\n", metrics->mae);
    fprintf(fp, "Entropy: %.4f bits/pixel\n", metrics->entropy);
    fprintf(fp, "Contrast: %.2f\n", metrics->contrast);
    fprintf(fp, "Energy: %.6f\n", metrics->energy);
    fprintf(fp, "Homogeneity: %.4f\n", metrics->homogeneity);
    fprintf(fp, "Edge Strength: %.2f\n", metrics->edge_strength);
    fprintf(fp, "Edge Density: %.2f%%\n", metrics->edge_density * 100);
    fprintf(fp, "Colorfulness: %.2f\n", metrics->colorfulness);
    fprintf(fp, "Quality Level: %s\n", metrics->quality_level);
    
    fclose(fp);
}

// ============================================================================
// 7. 使用示例
// ============================================================================

/**
 * @brief 演示如何使用评估函数
 */
void mat_evaluation_demo(const char* original_file, const char* processed_file) {
    // 假设有bmp_io.h提供的读取函数
    extern Mat* bmp_read(const char* filename);
    
    // 1. 读取图像
    Mat* original = bmp_read(original_file);
    Mat* processed = bmp_read(processed_file);
    
    if (!original || !processed) {
        printf("Failed to load images\n");
        return;
    }
    
    // 2. 计算统计信息
    printf("\n【原图统计】\n");
    ImageStatistics stats_r = mat_calculate_statistics(original, 2);
    ImageStatistics stats_g = mat_calculate_statistics(original, 1);
    ImageStatistics stats_b = mat_calculate_statistics(original, 0);
    
    printf("R通道 - 均值:%.2f, 标准差:%.2f, 范围:[%.0f,%.0f]\n", 
           stats_r.mean, stats_r.std_dev, stats_r.min_val, stats_r.max_val);
    printf("G通道 - 均值:%.2f, 标准差:%.2f, 范围:[%.0f,%.0f]\n", 
           stats_g.mean, stats_g.std_dev, stats_g.min_val, stats_g.max_val);
    printf("B通道 - 均值:%.2f, 标准差:%.2f, 范围:[%.0f,%.0f]\n", 
           stats_b.mean, stats_b.std_dev, stats_b.min_val, stats_b.max_val);
    
    // 3. 计算直方图
    Histogram hist = mat_calculate_histogram(original, 1); // G通道
    mat_print_histogram_info(&hist);
    
    // 4. 综合质量评估
    QualityMetrics metrics = mat_evaluate_quality(original, processed);
    mat_print_quality_report(&metrics);
    
    // 5. 保存报告
    mat_save_quality_report("evaluation_report.txt", &metrics);
    
    // 6. 释放资源
    mat_release(&original);
    mat_release(&processed);
}