/*
 * 图像增强模块（enhance.h）
 *
 * 说明：
 *  - 这里提供对外的图像增强接口，仅依赖核心的 Mat 数据结构。
 *  - 具体实现见 `algorithm/src/enhance.c`。
 *  - 所有接口都遵循“src 为输入，dst 可选输出”的风格，便于链式调用。
 */
#ifndef ENHANCE_H_
#define ENHANCE_H_

#include "../../mat/bmp_core.h"
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 直方图均衡化
 * @param src 源图像
 * @param dst 目标图像（可为NULL，函数会创建）
 * @return Mat* 处理后的图像
 */
Mat* bmp_equalize_hist(Mat* src, Mat* dst);

/**
 * @brief Gamma校正
 * @param src 源图像
 * @param dst 目标图像（可为NULL，函数会创建）
 * @param gamma Gamma值（>0，<1变亮，>1变暗）
 * @return Mat* 处理后的图像
 */
Mat* bmp_gamma_correction(Mat* src, Mat* dst, float gamma);

/**
 * @brief 对比度调整（线性拉伸）
 * @param src 源图像
 * @param dst 目标图像（可为NULL，函数会创建）
 * @param contrast 对比度系数，>1 增强对比度，0~1 降低对比度
 */
Mat* bmp_adjust_contrast(Mat* src, Mat* dst, float contrast);

/**
 * @brief 亮度调整（整体偏移）
 * @param src 源图像
 * @param dst 目标图像（可为NULL，函数会创建）
 * @param brightness 亮度偏移，正数变亮，负数变暗
 */
Mat* bmp_adjust_brightness(Mat* src, Mat* dst, int brightness);

/**
 * @brief 同时调整对比度和亮度
 * @param src 源图像
 * @param dst 目标图像（可为NULL，函数会创建）
 * @param contrast 对比度系数
 * @param brightness 亮度偏移
 */
Mat* bmp_adjust_contrast_brightness(Mat* src, Mat* dst, float contrast, int brightness);

/**
 * @brief 对数变换（增强暗部细节）
 * @param src 源图像
 * @param dst 目标图像（可为NULL，函数会创建）
 * @param c   系数，<=0 时内部自动按 255/log(1+255) 计算
 */
Mat* bmp_log_transform(Mat* src, Mat* dst, float c);

/**
 * @brief 幂次变换（一般形式的 Gamma 变换）
 * @param src 源图像
 * @param dst 目标图像（可为NULL，函数会创建）
 * @param c   系数（>0）
 * @param gamma Gamma 指数（>0）
 */
Mat* bmp_power_transform(Mat* src, Mat* dst, float c, float gamma);

/**
 * @brief 分段线性变换（对比度拉伸）
 * @param src 源图像
 * @param dst 目标图像（可为NULL，函数会创建）
 * @param x1 第一个分段的横坐标（0~255）
 * @param y1 第一个分段的纵坐标（0~255）
 * @param x2 第二个分段的横坐标（0~255，且 x2>x1）
 * @param y2 第二个分段的纵坐标（0~255）
 */
Mat* bmp_piecewise_linear_transform(Mat* src, Mat* dst,
                                    int x1, int y1, int x2, int y2);

/**
 * @brief 自适应直方图均衡化（CLAHE，简化实现）
 * @param src 源图像
 * @param dst 目标图像（可为NULL，函数会创建）
 * @param tile_size   小块尺寸（如 8、16）
 * @param clip_limit  对比度限制系数（>0）
 */
Mat* bmp_clahe(Mat* src, Mat* dst, int tile_size, float clip_limit);

#ifdef __cplusplus
}
#endif

#endif
