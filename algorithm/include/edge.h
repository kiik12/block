/**
 * @file edge.h
 * @brief 边缘检测算法接口
 */

#ifndef EDGE_H_
#define EDGE_H_

#include "../../mat/bmp_core.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Sobel边缘检测
 * @param src 源图像
 * @param dst 目标图像（可为NULL，函数会创建）
 * @param direction 方向：0=X方向，1=Y方向，2=组合（梯度幅值）
 * @return Mat* 处理后的图像
 */
Mat* bmp_sobel_edge(Mat* src, Mat* dst, int direction);

/**
 * @brief Canny边缘检测
 * @param src 源图像
 * @param dst 目标图像（可为NULL，函数会创建）
 * @param low_threshold 低阈值
 * @param high_threshold 高阈值
 * @return Mat* 处理后的图像
 */
Mat* bmp_canny_edge(Mat* src, Mat* dst, float low_threshold, float high_threshold);

/**
 * @brief Laplacian边缘检测
 * @param src 源图像
 * @param dst 目标图像（可为NULL，函数会创建）
 * @return Mat* 处理后的图像
 */
Mat* bmp_laplacian_edge(Mat* src, Mat* dst);

#ifdef __cplusplus
}
#endif

#endif // EDGE_H_
