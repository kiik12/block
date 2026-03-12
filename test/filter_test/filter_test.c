/**
 * @file filter_test.c
 * @brief 滤波算法自测程序
 *
 * 功能：
 *  - 从 data/bmp/lena.bmp 读取图像
 *  - 依次测试均值、高斯、中值、锐化滤波
 *  - 将结果写入当前目录的 output_*.bmp
 */

#include <stdio.h>
#include "bmp_core.h"
#include "bmp_io.h"
#include "filter.h"

int main(void) {
    BmpErrorCode err = BMP_SUCCESS;
    Mat* src = bmp_read("../data/bmp/lena.bmp", &err);
    if (!src) {
        printf("读取 lena.bmp 失败: %s\n", bmp_get_error_string());
        return 1;
    }

    Mat* dst = NULL;

    /* 1. 均值滤波 */
    printf("测试均值滤波...\n");
    dst = bmp_blur(src, NULL, 5, BORDER_REFLECT);
    if (dst && bmp_write("../data/out/output_blur.bmp", dst, &err)) {
        printf("output_blur.bmp 写入成功\n");
    }
    mat_release(&dst);

    /* 2. 高斯滤波 */
    printf("测试高斯滤波...\n");
    dst = bmp_gaussian_blur(src, NULL, 5, 1.0f, BORDER_REFLECT);
    if (dst && bmp_write("../data/out/output_gaussian.bmp", dst, &err)) {
        printf("output_gaussian.bmp 写入成功\n");
    }
    mat_release(&dst);

    /* 3. 中值滤波 */
    printf("测试中值滤波...\n");
    dst = bmp_median_blur(src, NULL, 5, BORDER_REFLECT);
    if (dst && bmp_write("../data/out/output_median.bmp", dst, &err)) {
        printf("output_median.bmp 写入成功\n");
    }
    mat_release(&dst);

    /* 4. 锐化滤波 */
    printf("测试锐化滤波...\n");
    dst = bmp_sharpen(src, NULL, 1.0f, BORDER_REFLECT);
    if (dst && bmp_write("../data/out/output_sharpen.bmp", dst, &err)) {
        printf("output_sharpen.bmp 写入成功\n");
    }
    mat_release(&dst);

    mat_release(&src);
    printf("filter_test 完成。\n");
    return 0;
}




