/*
 * 几何变换模块（transform.h）
 *
 * 说明：
 *  - 提供缩放、旋转、平移、翻转等几何操作接口。
 *  - 仅依赖核心 Mat 结构，便于在命令行工具或上层应用中直接调用。
 *  - 实现位于 `algorithm/src/transform.c`。
 */
#ifndef TRANSFORM_H_
#define TRANSFORM_H_

#include "../../mat/bmp_core.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 图像缩放
 * @param src 源图像
 * @param dst 目标图像（可为NULL，函数会创建）
 * @param new_width  目标宽度
 * @param new_height 目标高度
 * @param interpolation 插值方式：0=最近邻，非0=双线性
 */
Mat* bmp_resize(Mat* src, Mat* dst, int new_width, int new_height, int interpolation);

/**
 * @brief 图像旋转（以图像中心为轴）
 * @param src 源图像
 * @param dst 目标图像（可为NULL，函数会创建）
 * @param angle_degrees 旋转角度（单位：度，逆时针为正）
 * @param interpolation 插值方式：0=最近邻，非0=双线性
 */
Mat* bmp_rotate(Mat* src, Mat* dst, float angle_degrees, int interpolation);

/**
 * @brief 图像平移
 * @param src 源图像
 * @param dst 目标图像（可为NULL，函数会创建）
 * @param dx  X 方向平移像素数（右正左负）
 * @param dy  Y 方向平移像素数（下正上负）
 * @param fill_value 超出区域的填充值（0~255）
 */
Mat* bmp_translate(Mat* src, Mat* dst, int dx, int dy, int fill_value);

/**
 * @brief 图像翻转
 * @param src 源图像
 * @param dst 目标图像（可为NULL，函数会创建）
 * @param flip_code 翻转方式：0=水平，1=垂直，2=水平+垂直
 */
Mat* bmp_flip(Mat* src, Mat* dst, int flip_code);

#ifdef __cplusplus
}
#endif

#endif /* TRANSFORM_H_ */
