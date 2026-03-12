/**
 * @file edge_test.c
 * @brief 边缘检测算法自测程序
 *
 * 功能：
 *  - 从 data/bmp/lena.bmp 读取图像
 *  - 测试 Sobel / Canny / Laplacian 三种边缘检测
 *  - 输出到当前目录：edge_sobel.bmp / edge_canny.bmp / edge_lap.bmp
 */

#include <stdio.h>
#include "bmp_core.h"
#include "bmp_io.h"
#include "edge.h"

int main(void) {
    BmpErrorCode err = BMP_SUCCESS;
    Mat* src = bmp_read("../data/bmp/lena.bmp", &err);
    if (!src) {
        printf("读取 lena.bmp 失败: %s\n", bmp_get_error_string());
        return 1;
    }

    Mat* dst = NULL;

    /* 1. Sobel 组合方向 */
    printf("测试 Sobel 边缘...\n");
    dst = bmp_sobel_edge(src, NULL, 2);
    if (dst && bmp_write("../data/out/edge_sobel.bmp", dst, &err)) {
        printf("edge_sobel.bmp 写入成功\n");
    }
    mat_release(&dst);

    /* 2. Canny */
    printf("测试 Canny 边缘...\n");
    dst = bmp_canny_edge(src, NULL, 50.0f, 150.0f);
    if (dst && bmp_write("../data/out/edge_canny.bmp", dst, &err)) {
        printf("edge_canny.bmp 写入成功\n");
    }
    mat_release(&dst);

    /* 3. Laplacian */
    printf("测试 Laplacian 边缘...\n");
    dst = bmp_laplacian_edge(src, NULL);
    if (dst && bmp_write("../data/out/edge_lap.bmp", dst, &err)) {
        printf("edge_lap.bmp 写入成功\n");
    }
    mat_release(&dst);

    mat_release(&src);
    printf("edge_test 完成。\n");
    return 0;
}




