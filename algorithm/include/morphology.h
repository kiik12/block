/**
 * @file morphology.h
 * @brief 形态学操作接口
 */

#ifndef MORPHOLOGY_H_
#define MORPHOLOGY_H_

#include "../../mat/bmp_core.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 腐蚀操作
 * @param src 源图像
 * @param dst 目标图像（可为NULL，函数会创建）
 * @param kernel_size 结构元素大小（必须是奇数）
 * @return Mat* 处理后的图像
 */
Mat* bmp_erode(Mat* src, Mat* dst, int kernel_size);

/**
 * @brief 膨胀操作
 * @param src 源图像
 * @param dst 目标图像（可为NULL，函数会创建）
 * @param kernel_size 结构元素大小（必须是奇数）
 * @return Mat* 处理后的图像
 */
Mat* bmp_dilate(Mat* src, Mat* dst, int kernel_size);

/**
 * @brief 开运算（先腐蚀后膨胀）
 * @param src 源图像
 * @param dst 目标图像（可为NULL，函数会创建）
 * @param kernel_size 结构元素大小（必须是奇数）
 * @return Mat* 处理后的图像
 */
Mat* bmp_morphology_open(Mat* src, Mat* dst, int kernel_size);

/**
 * @brief 闭运算（先膨胀后腐蚀）
 * @param src 源图像
 * @param dst 目标图像（可为NULL，函数会创建）
 * @param kernel_size 结构元素大小（必须是奇数）
 * @return Mat* 处理后的图像
 */
Mat* bmp_morphology_close(Mat* src, Mat* dst, int kernel_size);

/**
 * @brief 形态学梯度（膨胀 - 腐蚀）
 * @param src 源图像
 * @param dst 目标图像（可为NULL，函数会创建）
 * @param kernel_size 结构元素大小（必须是奇数）
 * @return Mat* 处理后的图像
 */
Mat* bmp_morphology_gradient(Mat* src, Mat* dst, int kernel_size);

/**
 * @brief 顶帽运算（原图 - 开运算）
 * @param src 源图像
 * @param dst 目标图像（可为NULL，函数会创建）
 * @param kernel_size 结构元素大小（必须是奇数）
 * @return Mat* 处理后的图像
 */
Mat* bmp_morphology_tophat(Mat* src, Mat* dst, int kernel_size);

/**
 * @brief 黑帽运算（闭运算 - 原图）
 * @param src 源图像
 * @param dst 目标图像（可为NULL，函数会创建）
 * @param kernel_size 结构元素大小（必须是奇数）
 * @return Mat* 处理后的图像
 */
Mat* bmp_morphology_blackhat(Mat* src, Mat* dst, int kernel_size);

#ifdef __cplusplus
}
#endif

#endif // MORPHOLOGY_H_
