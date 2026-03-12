/**
 * @file image_evaluation.h
 * @brief 图像质量评估算法接口
 */

#ifndef IMAGE_EVALUATION_H
#define IMAGE_EVALUATION_H

#include "bmp_core.h"

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// 数据结构声明
// ============================================================================

typedef struct {
    double min_val;
    double max_val;
    double mean;
    double variance;
    double std_dev;
    double dynamic_range;
} ImageStatistics;

typedef struct {
    int bins[256];
    double pdf[256];
    double cdf[256];
    int total_pixels;
    int valid_range_min;
    int valid_range_max;
} Histogram;

typedef struct {
    // 基础质量指标
    double psnr;
    double ssim;
    double rmse;
    double mae;
    
    // 信息量指标
    double entropy;
    double contrast;
    double energy;
    double homogeneity;
    
    // 边缘指标
    double edge_strength;
    double edge_density;
    
    // 色彩指标
    double colorfulness;
    
    char quality_level[32];
} QualityMetrics;

// ============================================================================
// 基础统计接口
// ============================================================================

ImageStatistics mat_calculate_statistics(const Mat* src, int channel);
Histogram mat_calculate_histogram(const Mat* src, int channel);
void mat_print_histogram_info(const Histogram* hist);

// ============================================================================
// 质量评估接口
// ============================================================================

double mat_calculate_psnr(const Mat* original, const Mat* processed);
double mat_calculate_ssim(const Mat* img1, const Mat* img2);
double mat_calculate_entropy(const Mat* src, int channel);
double mat_calculate_contrast(const Mat* src, int channel);
double mat_calculate_energy(const Mat* src, int channel);
double mat_calculate_homogeneity(const Mat* src, int channel);

// ============================================================================
// 边缘评估接口
// ============================================================================

Mat* mat_sobel_edges(const Mat* src);
double mat_edge_strength(const Mat* src);
double mat_edge_density(const Mat* src, int threshold);

// ============================================================================
// 色彩评估接口
// ============================================================================

double mat_colorfulness(const Mat* src);

// ============================================================================
// 综合评估接口
// ============================================================================

QualityMetrics mat_evaluate_quality(const Mat* original, const Mat* processed);
void mat_print_quality_report(const QualityMetrics* metrics);
void mat_save_quality_report(const char* filename, const QualityMetrics* metrics);

#ifdef __cplusplus
}
#endif

#endif // IMAGE_EVALUATION_H