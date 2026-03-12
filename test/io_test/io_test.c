#include <stdio.h>
#include "bmp_core.h"
#include "bmp_io.h"

int main(void) {
    BmpErrorCode error_code = BMP_SUCCESS;

    Mat *read_bmp = bmp_read("../data/bmp/apple.bmp", &error_code);
    if(read_bmp == NULL)
    {
        printf("读取失败！\n");
        printf("错误代码: %d\n", error_code);
        printf("错误信息: %s\n", bmp_get_error_string());
        return 1;
    }

    printf("读取成功！图像尺寸: %d x %d\n", 
           mat_rows(read_bmp), mat_cols(read_bmp));

    if(!bmp_write("../data/out/app.bmp", read_bmp, &error_code))
    {
        printf("写入失败！\n");
        printf("错误代码: %d\n", error_code);
        printf("错误信息: %s\n", bmp_get_error_string());
    }
    else
    {
        printf("写入成功！\n");
    }

    mat_release(&read_bmp);
    return 0;
}