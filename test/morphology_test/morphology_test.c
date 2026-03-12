/**
 * @file morphology_test.c
 * @brief 形态学算法自测程序
 *
 *  - 从 data/bmp/lena.bmp 读取图像
 *  - 测试腐蚀、膨胀、开闭运算、梯度、顶帽、黑帽
 */

#include <stdio.h>
#include "bmp_core.h"
#include "bmp_io.h"
#include "morphology.h"

int main(void) {
    BmpErrorCode err = BMP_SUCCESS;
    Mat* src = bmp_read("../data/bmp/lena.bmp", &err);
    if (!src) {
        printf("读取 lena.bmp 失败: %s\n", bmp_get_error_string());
        return 1;
    }

    Mat* dst = NULL;
    int k = 3;

    printf("测试腐蚀...\n");
    dst = bmp_erode(src, NULL, k);
    if (dst && bmp_write("../data/out/morph_erode.bmp", dst, &err)) {
        printf("morph_erode.bmp 写入成功\n");
    }
    mat_release(&dst);

    printf("测试膨胀...\n");
    dst = bmp_dilate(src, NULL, k);
    if (dst && bmp_write("../data/out/morph_dilate.bmp", dst, &err)) {
        printf("morph_dilate.bmp 写入成功\n");
    }
    mat_release(&dst);

    printf("测试开运算...\n");
    dst = bmp_morphology_open(src, NULL, k);
    if (dst && bmp_write("../data/out/morph_open.bmp", dst, &err)) {
        printf("morph_open.bmp 写入成功\n");
    }
    mat_release(&dst);

    printf("测试闭运算...\n");
    dst = bmp_morphology_close(src, NULL, k);
    if (dst && bmp_write("../data/out/morph_close.bmp", dst, &err)) {
        printf("morph_close.bmp 写入成功\n");
    }
    mat_release(&dst);

    printf("测试形态学梯度...\n");
    dst = bmp_morphology_gradient(src, NULL, k);
    if (dst && bmp_write("../data/out/morph_gradient.bmp", dst, &err)) {
        printf("morph_gradient.bmp 写入成功\n");
    }
    mat_release(&dst);

    printf("测试顶帽...\n");
    dst = bmp_morphology_tophat(src, NULL, k);
    if (dst && bmp_write("../data/out/morph_tophat.bmp", dst, &err)) {
        printf("morph_tophat.bmp 写入成功\n");
    }
    mat_release(&dst);

    printf("测试黑帽...\n");
    dst = bmp_morphology_blackhat(src, NULL, k);
    if (dst && bmp_write("../data/out/morph_blackhat.bmp", dst, &err)) {
        printf("morph_blackhat.bmp 写入成功\n");
    }
    mat_release(&dst);

    mat_release(&src);
    printf("morphology_test 完成。\n");
    return 0;
}




