/**
 * @file transform_test.c
 * @brief 几何变换算法自测程序
 *
 *  - 从 data/bmp/lena.bmp 读取图像
 *  - 测试缩放、旋转、平移、翻转
 */

#include <stdio.h>
#include "bmp_core.h"
#include "bmp_io.h"
#include "transform.h"

int main(void) {
    BmpErrorCode err = BMP_SUCCESS;
    Mat* src = bmp_read("../data/bmp/lena.bmp", &err);
    if (!src) {
        printf("读取 lena.bmp 失败: %s\n", bmp_get_error_string());
        return 1;
    }

    Mat* dst = NULL;

    printf("测试缩放...\n");
    dst = bmp_resize(src, NULL, 256, 256, 1); /* 双线性 */
    if (dst && bmp_write("../data/out/transform_resize.bmp", dst, &err)) {
        printf("transform_resize.bmp 写入成功\n");
    }
    mat_release(&dst);

    printf("测试旋转...\n");
    dst = bmp_rotate(src, NULL, 30.0f, 1);
    if (dst && bmp_write("../data/out/transform_rotate.bmp", dst, &err)) {
        printf("transform_rotate.bmp 写入成功\n");
    }
    mat_release(&dst);

    printf("测试平移...\n");
    dst = bmp_translate(src, NULL, 50, 30, 0);
    if (dst && bmp_write("../data/out/transform_translate.bmp", dst, &err)) {
        printf("transform_translate.bmp 写入成功\n");
    }
    mat_release(&dst);

    printf("测试翻转...\n");
    dst = bmp_flip(src, NULL, 0); /* 水平翻转 */
    if (dst && bmp_write("../data/out/transform_flip.bmp", dst, &err)) {
        printf("transform_flip.bmp 写入成功\n");
    }
    mat_release(&dst);

    mat_release(&src);
    printf("transform_test 完成。\n");
    return 0;
}




