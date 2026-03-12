/**
 * @file filter.h
 * @brief 图像滤波算法接口
 */

#ifndef FILTER_H_
#define FILTER_H_

#include "../../mat/bmp_core.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 均值滤波（盒状滤波）
 * @param src 源图像
 * @param dst 目标图像（可为NULL，函数会创建）
 * @param kernel_size 核大小（必须是奇数，如3, 5, 7等）
 * @param border_type 边界处理方式
 * @return Mat* 处理后的图像
 */
Mat* bmp_blur(Mat* src, Mat* dst, int kernel_size, BorderType border_type);

/**
 * @brief 高斯滤波
 * @param src 源图像
 * @param dst 目标图像（可为NULL，函数会创建）
 * @param kernel_size 核大小（必须是奇数）
 * @param sigma 高斯标准差
 * @param border_type 边界处理方式
 * @return Mat* 处理后的图像
 */
Mat* bmp_gaussian_blur(Mat* src, Mat* dst, int kernel_size, float sigma, BorderType border_type);

/**
 * @brief 中值滤波（去噪）
 * @param src 源图像
 * @param dst 目标图像（可为NULL，函数会创建）
 * @param kernel_size 核大小（必须是奇数）
 * @param border_type 边界处理方式
 * @return Mat* 处理后的图像
 */
Mat* bmp_median_blur(Mat* src, Mat* dst, int kernel_size, BorderType border_type);

/**
 * @brief 锐化滤波
 * @param src 源图像
 * @param dst 目标图像（可为NULL，函数会创建）
 * @param strength 锐化强度（0.0-1.0，值越大越锐利）
 * @param border_type 边界处理方式
 * @return Mat* 处理后的图像
 */
Mat* bmp_sharpen(Mat* src, Mat* dst, float strength, BorderType border_type);

#ifdef __cplusplus
}
#endif

#endif // FILTER_H_
