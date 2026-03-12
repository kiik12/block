/**
 * @file equlize_hist_test.c
 * @brief 图像增强模块自测程序（直方图均衡化）
 *
 * 功能：
 *  - 从 data/bmp/lena.bmp 读取图像
 *  - 执行直方图均衡化
 *  - 将结果写入当前目录 hist_equalized.bmp
 */

#include <stdio.h>
#include "enhance.h"
#include "bmp_core.h"
#include "bmp_io.h"

int main(void) {
    BmpErrorCode err = BMP_SUCCESS;

    /* 读取测试图像 */
    Mat* img = bmp_read("../data/bmp/lena.bmp", &err);
    if (!img) {
        printf("读取 lena.bmp 失败: %s\n", bmp_get_error_string());
        return 1;
    }

    printf("测试直方图均衡化...\n");

    Mat* equalized = bmp_equalize_hist(img, NULL);
    if (!equalized) {
        printf("直方图均衡化失败\n");
        mat_release(&img);
        return 1;
    }

    if (bmp_write("../data/out/hist_equalized.bmp", equalized, &err)) {
        printf("hist_equalized.bmp 写入成功\n");
    } else {
        printf("写入失败: %s\n", bmp_get_error_string());
    }

    mat_release(&equalized);
    mat_release(&img);
    printf("enhance_test 完成。\n");
    return 0;
}