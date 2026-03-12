/**
 * @file bmp_tool.c
 * @brief 命令行图像处理工具（类似 ffmpeg 的用法）
 *
 * 设计目标：
 *  1. 统一入口：通过子命令选择算法类别（enhance/filter/edge/morph/transform）
 *  2. 简单参数：优先支持当前已经实现的核心算法，参数尽量直观
 *  3. 只依赖本项目库：mat / bmp_io / algorithm
 *
 * 示例：
 *   # 直方图均衡化
 *   bmp_tool enhance equalize_hist -i in.bmp -o out.bmp
 *
 *   # Gamma 校正（gamma=0.5）
 *   bmp_tool enhance gamma 0.5 -i in.bmp -o out.bmp
 *
 *   # 高斯滤波（核大小5，sigma=1.0）
 *   bmp_tool filter gaussian 5 1.0 -i in.bmp -o out.bmp
 *
 *   # Sobel 边缘（组合方向）
 *   bmp_tool edge sobel 2 -i in.bmp -o out.bmp
 *
 *   # Canny 边缘
 *   bmp_tool edge canny 50 150 -i in.bmp -o out.bmp
 *
 *   # 图像缩放到 640x480（双线性）
 *   bmp_tool transform resize 640 480 bilinear -i in.bmp -o out.bmp
 *
 *   # 逆时针旋转 30 度
 *   bmp_tool transform rotate 30 bilinear -i in.bmp -o out.bmp
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bmp_core.h"
#include "bmp_io.h"

#include "enhance.h"
#include "filter.h"
#include "edge.h"
#include "morphology.h"
#include "transform.h"

/* 简单字符串比较宏，避免写很多 strcmp(...) == 0 */
#define STREQ(a, b) (strcmp((a), (b)) == 0)

/* 打印总帮助信息 */
static void print_global_help(void) {
    printf("bmp_tool - 24位BMP图像处理命令行工具\n\n");
    printf("用法:\n");
    printf("  bmp_tool <category> <operation> [params...] -i <input.bmp> -o <output.bmp>\n\n");
    printf("类别(category)与操作(operation)：\n");
    printf("  enhance   equalize_hist | gamma | contrast | brightness | cb | log | power | piecewise | clahe\n");
    printf("  filter    blur | gaussian | median | sharpen\n");
    printf("  edge      sobel | canny | laplacian\n");
    printf("  morph     erode | dilate | open | close | gradient | tophat | blackhat\n");
    printf("  transform resize | rotate | translate | flip\n");
    printf("\n使用示例请参考项目 README 或运行:\n");
    printf("  bmp_tool help enhance\n");
}

/* 各子模块帮助，仅简要说明参数含义 */
static void print_help_enhance(void) {
    printf("增强(enhance)子命令用法:\n");
    printf("  bmp_tool enhance equalize_hist -i in.bmp -o out.bmp\n");
    printf("  bmp_tool enhance gamma <gamma> -i in.bmp -o out.bmp\n");
    printf("  bmp_tool enhance contrast <c> -i in.bmp -o out.bmp          # c>1 增强, 0<c<1 降低\n");
    printf("  bmp_tool enhance brightness <b> -i in.bmp -o out.bmp        # b 正负整数\n");
    printf("  bmp_tool enhance cb <c> <b> -i in.bmp -o out.bmp            # 同时调对比度亮度\n");
    printf("  bmp_tool enhance log [c] -i in.bmp -o out.bmp               # c<=0 使用默认\n");
    printf("  bmp_tool enhance power <c> <gamma> -i in.bmp -o out.bmp\n");
    printf("  bmp_tool enhance piecewise <x1> <y1> <x2> <y2> -i in -o out\n");
    printf("  bmp_tool enhance clahe <tile_size> <clip_limit> -i in -o out\n");
}

static void print_help_filter(void) {
    printf("滤波(filter)子命令用法:\n");
    printf("  bmp_tool filter blur <ksize> -i in.bmp -o out.bmp              # 均值滤波, ksize=3/5/7...\n");
    printf("  bmp_tool filter gaussian <ksize> <sigma> -i in -o out\n");
    printf("  bmp_tool filter median <ksize> -i in -o out\n");
    printf("  bmp_tool filter sharpen <strength> -i in -o out                # strength 0.0~1.0\n");
}

static void print_help_edge(void) {
    printf("边缘(edge)子命令用法:\n");
    printf("  bmp_tool edge sobel <dir> -i in.bmp -o out.bmp   # dir: 0=X,1=Y,2=组合\n");
    printf("  bmp_tool edge canny <low> <high> -i in -o out\n");
    printf("  bmp_tool edge laplacian -i in -o out\n");
}

static void print_help_morph(void) {
    printf("形态学(morph)子命令用法:\n");
    printf("  bmp_tool morph erode <ksize> -i in -o out\n");
    printf("  bmp_tool morph dilate <ksize> -i in -o out\n");
    printf("  bmp_tool morph open <ksize> -i in -o out\n");
    printf("  bmp_tool morph close <ksize> -i in -o out\n");
    printf("  bmp_tool morph gradient <ksize> -i in -o out\n");
    printf("  bmp_tool morph tophat <ksize> -i in -o out\n");
    printf("  bmp_tool morph blackhat <ksize> -i in -o out\n");
}

static void print_help_transform(void) {
    printf("几何变换(transform)子命令用法:\n");
    printf("  bmp_tool transform resize <w> <h> <nearest|bilinear> -i in -o out\n");
    printf("  bmp_tool transform rotate <angle_deg> <nearest|bilinear> -i in -o out\n");
    printf("  bmp_tool transform translate <dx> <dy> [fill] -i in -o out\n");
    printf("  bmp_tool transform flip <h|v|hv> -i in -o out\n");
}

/* 从命令行参数解析 -i / -o 选项 */
static int parse_io_args(int argc, char** argv, const char** in_path, const char** out_path) {
    *in_path = NULL;
    *out_path = NULL;

    for (int i = 0; i < argc; i++) {
        if (STREQ(argv[i], "-i") && i + 1 < argc) {
            *in_path = argv[i + 1];
            i++;
        } else if (STREQ(argv[i], "-o") && i + 1 < argc) {
            *out_path = argv[i + 1];
            i++;
        }
    }

    if (!*in_path || !*out_path) {
        fprintf(stderr, "错误：必须同时指定 -i <输入> 和 -o <输出>\n");
        return -1;
    }
    return 0;
}

/* 统一读取 BMP 的小工具函数 */
static Mat* load_bmp_or_die(const char* path) {
    BmpErrorCode err = BMP_SUCCESS;
    Mat* img = bmp_read(path, &err);
    if (!img) {
        fprintf(stderr, "读取 BMP 失败: %s (code=%d)\n", bmp_get_error_string(), err);
        exit(1);
    }
    return img;
}

/* 统一写 BMP 的小工具函数 */
static void save_bmp_or_die(const char* path, const Mat* img) {
    BmpErrorCode err = BMP_SUCCESS;
    if (!bmp_write(path, img, &err)) {
        fprintf(stderr, "写入 BMP 失败: %s (code=%d)\n", bmp_get_error_string(), err);
        exit(1);
    }
}

/* ------------------------ enhance 子命令实现 ------------------------ */

static int cmd_enhance(int argc, char** argv) {
    if (argc < 1) {
        print_help_enhance();
        return -1;
    }

    const char* op = argv[0];
    const char* in_path = NULL;
    const char* out_path = NULL;

    /* 解析 -i / -o，位置在参数末尾 */
    if (parse_io_args(argc, argv, &in_path, &out_path) != 0) {
        print_help_enhance();
        return -1;
    }

    Mat* src = load_bmp_or_die(in_path);
    Mat* dst = NULL;

    if (STREQ(op, "equalize_hist")) {
        dst = bmp_equalize_hist(src, NULL);
    } else if (STREQ(op, "gamma")) {
        if (argc < 2) {
            fprintf(stderr, "缺少 gamma 参数\n");
            print_help_enhance();
            mat_release(&src);
            return -1;
        }
        float gamma = (float)atof(argv[1]);
        dst = bmp_gamma_correction(src, NULL, gamma);
    } else if (STREQ(op, "contrast")) {
        if (argc < 2) {
            fprintf(stderr, "缺少 contrast 参数\n");
            print_help_enhance();
            mat_release(&src);
            return -1;
        }
        float c = (float)atof(argv[1]);
        dst = bmp_adjust_contrast(src, NULL, c);
    } else if (STREQ(op, "brightness")) {
        if (argc < 2) {
            fprintf(stderr, "缺少 brightness 参数\n");
            print_help_enhance();
            mat_release(&src);
            return -1;
        }
        int b = atoi(argv[1]);
        dst = bmp_adjust_brightness(src, NULL, b);
    } else if (STREQ(op, "cb")) {
        if (argc < 3) {
            fprintf(stderr, "缺少 contrast/brightness 参数\n");
            print_help_enhance();
            mat_release(&src);
            return -1;
        }
        float c = (float)atof(argv[1]);
        int b = atoi(argv[2]);
        dst = bmp_adjust_contrast_brightness(src, NULL, c, b);
    } else if (STREQ(op, "log")) {
        float c = 0.0f;
        if (argc >= 2) {
            c = (float)atof(argv[1]);
        }
        dst = bmp_log_transform(src, NULL, c);
    } else if (STREQ(op, "power")) {
        if (argc < 3) {
            fprintf(stderr, "缺少 c/gamma 参数\n");
            print_help_enhance();
            mat_release(&src);
            return -1;
        }
        float c = (float)atof(argv[1]);
        float gamma = (float)atof(argv[2]);
        dst = bmp_power_transform(src, NULL, c, gamma);
    } else if (STREQ(op, "piecewise")) {
        if (argc < 5) {
            fprintf(stderr, "缺少 x1 y1 x2 y2 参数\n");
            print_help_enhance();
            mat_release(&src);
            return -1;
        }
        int x1 = atoi(argv[1]);
        int y1 = atoi(argv[2]);
        int x2 = atoi(argv[3]);
        int y2 = atoi(argv[4]);
        dst = bmp_piecewise_linear_transform(src, NULL, x1, y1, x2, y2);
    } else if (STREQ(op, "clahe")) {
        if (argc < 3) {
            fprintf(stderr, "缺少 tile_size / clip_limit 参数\n");
            print_help_enhance();
            mat_release(&src);
            return -1;
        }
        int tile = atoi(argv[1]);
        float clip = (float)atof(argv[2]);
        dst = bmp_clahe(src, NULL, tile, clip);
    } else {
        fprintf(stderr, "未知增强操作: %s\n", op);
        print_help_enhance();
        mat_release(&src);
        return -1;
    }

    if (!dst) {
        fprintf(stderr, "增强操作执行失败\n");
        mat_release(&src);
        return -1;
    }

    save_bmp_or_die(out_path, dst);
    mat_release(&src);
    mat_release(&dst);
    return 0;
}

/* ------------------------ filter 子命令实现 ------------------------ */

static int cmd_filter(int argc, char** argv) {
    if (argc < 1) {
        print_help_filter();
        return -1;
    }

    const char* op = argv[0];
    const char* in_path = NULL;
    const char* out_path = NULL;

    if (parse_io_args(argc, argv, &in_path, &out_path) != 0) {
        print_help_filter();
        return -1;
    }

    Mat* src = load_bmp_or_die(in_path);
    Mat* dst = NULL;

    if (STREQ(op, "blur")) {
        if (argc < 2) {
            fprintf(stderr, "缺少 kernel_size 参数\n");
            print_help_filter();
            mat_release(&src);
            return -1;
        }
        int k = atoi(argv[1]);
        dst = bmp_blur(src, NULL, k, BORDER_REFLECT);
    } else if (STREQ(op, "gaussian")) {
        if (argc < 3) {
            fprintf(stderr, "缺少 kernel_size / sigma 参数\n");
            print_help_filter();
            mat_release(&src);
            return -1;
        }
        int k = atoi(argv[1]);
        float sigma = (float)atof(argv[2]);
        dst = bmp_gaussian_blur(src, NULL, k, sigma, BORDER_REFLECT);
    } else if (STREQ(op, "median")) {
        if (argc < 2) {
            fprintf(stderr, "缺少 kernel_size 参数\n");
            print_help_filter();
            mat_release(&src);
            return -1;
        }
        int k = atoi(argv[1]);
        dst = bmp_median_blur(src, NULL, k, BORDER_REFLECT);
    } else if (STREQ(op, "sharpen")) {
        if (argc < 2) {
            fprintf(stderr, "缺少 strength 参数\n");
            print_help_filter();
            mat_release(&src);
            return -1;
        }
        float s = (float)atof(argv[1]);
        dst = bmp_sharpen(src, NULL, s, BORDER_REFLECT);
    } else {
        fprintf(stderr, "未知滤波操作: %s\n", op);
        print_help_filter();
        mat_release(&src);
        return -1;
    }

    if (!dst) {
        fprintf(stderr, "滤波操作执行失败\n");
        mat_release(&src);
        return -1;
    }

    save_bmp_or_die(out_path, dst);
    mat_release(&src);
    mat_release(&dst);
    return 0;
}

/* ------------------------ edge 子命令实现 ------------------------ */

static int cmd_edge(int argc, char** argv) {
    if (argc < 1) {
        print_help_edge();
        return -1;
    }

    const char* op = argv[0];
    const char* in_path = NULL;
    const char* out_path = NULL;

    if (parse_io_args(argc, argv, &in_path, &out_path) != 0) {
        print_help_edge();
        return -1;
    }

    Mat* src = load_bmp_or_die(in_path);
    Mat* dst = NULL;

    if (STREQ(op, "sobel")) {
        if (argc < 2) {
            fprintf(stderr, "缺少 direction 参数\n");
            print_help_edge();
            mat_release(&src);
            return -1;
        }
        int dir = atoi(argv[1]); /* 0=X,1=Y,2=组合 */
        dst = bmp_sobel_edge(src, NULL, dir);
    } else if (STREQ(op, "canny")) {
        if (argc < 3) {
            fprintf(stderr, "缺少 low/high 阈值参数\n");
            print_help_edge();
            mat_release(&src);
            return -1;
        }
        float low = (float)atof(argv[1]);
        float high = (float)atof(argv[2]);
        dst = bmp_canny_edge(src, NULL, low, high);
    } else if (STREQ(op, "laplacian")) {
        dst = bmp_laplacian_edge(src, NULL);
    } else {
        fprintf(stderr, "未知边缘操作: %s\n", op);
        print_help_edge();
        mat_release(&src);
        return -1;
    }

    if (!dst) {
        fprintf(stderr, "边缘检测执行失败\n");
        mat_release(&src);
        return -1;
    }

    save_bmp_or_die(out_path, dst);
    mat_release(&src);
    mat_release(&dst);
    return 0;
}

/* ------------------------ morph 子命令实现 ------------------------ */

static int cmd_morph(int argc, char** argv) {
    if (argc < 1) {
        print_help_morph();
        return -1;
    }

    const char* op = argv[0];
    const char* in_path = NULL;
    const char* out_path = NULL;

    if (parse_io_args(argc, argv, &in_path, &out_path) != 0) {
        print_help_morph();
        return -1;
    }

    Mat* src = load_bmp_or_die(in_path);
    Mat* dst = NULL;

    if (STREQ(op, "erode")) {
        int k = (argc >= 2) ? atoi(argv[1]) : 3;
        dst = bmp_erode(src, NULL, k);
    } else if (STREQ(op, "dilate")) {
        int k = (argc >= 2) ? atoi(argv[1]) : 3;
        dst = bmp_dilate(src, NULL, k);
    } else if (STREQ(op, "open")) {
        int k = (argc >= 2) ? atoi(argv[1]) : 3;
        dst = bmp_morphology_open(src, NULL, k);
    } else if (STREQ(op, "close")) {
        int k = (argc >= 2) ? atoi(argv[1]) : 3;
        dst = bmp_morphology_close(src, NULL, k);
    } else if (STREQ(op, "gradient")) {
        int k = (argc >= 2) ? atoi(argv[1]) : 3;
        dst = bmp_morphology_gradient(src, NULL, k);
    } else if (STREQ(op, "tophat")) {
        int k = (argc >= 2) ? atoi(argv[1]) : 3;
        dst = bmp_morphology_tophat(src, NULL, k);
    } else if (STREQ(op, "blackhat")) {
        int k = (argc >= 2) ? atoi(argv[1]) : 3;
        dst = bmp_morphology_blackhat(src, NULL, k);
    } else {
        fprintf(stderr, "未知形态学操作: %s\n", op);
        print_help_morph();
        mat_release(&src);
        return -1;
    }

    if (!dst) {
        fprintf(stderr, "形态学操作执行失败\n");
        mat_release(&src);
        return -1;
    }

    save_bmp_or_die(out_path, dst);
    mat_release(&src);
    mat_release(&dst);
    return 0;
}

/* ------------------------ transform 子命令实现 ------------------------ */

static int interp_from_str(const char* s) {
    if (STREQ(s, "nearest")) return 0;
    if (STREQ(s, "bilinear")) return 1;
    /* 默认使用双线性 */
    return 1;
}

static int flip_code_from_str(const char* s) {
    if (STREQ(s, "h")) return 0;
    if (STREQ(s, "v")) return 1;
    if (STREQ(s, "hv")) return 2;
    return 0;
}

static int cmd_transform(int argc, char** argv) {
    if (argc < 1) {
        print_help_transform();
        return -1;
    }

    const char* op = argv[0];
    const char* in_path = NULL;
    const char* out_path = NULL;

    if (parse_io_args(argc, argv, &in_path, &out_path) != 0) {
        print_help_transform();
        return -1;
    }

    Mat* src = load_bmp_or_die(in_path);
    Mat* dst = NULL;

    if (STREQ(op, "resize")) {
        if (argc < 4) {
            fprintf(stderr, "缺少 w h interp 参数\n");
            print_help_transform();
            mat_release(&src);
            return -1;
        }
        int w = atoi(argv[1]);
        int h = atoi(argv[2]);
        int interp = interp_from_str(argv[3]);
        dst = bmp_resize(src, NULL, w, h, interp);
    } else if (STREQ(op, "rotate")) {
        if (argc < 3) {
            fprintf(stderr, "缺少 angle interp 参数\n");
            print_help_transform();
            mat_release(&src);
            return -1;
        }
        float angle = (float)atof(argv[1]);
        int interp = interp_from_str(argv[2]);
        dst = bmp_rotate(src, NULL, angle, interp);
    } else if (STREQ(op, "translate")) {
        if (argc < 3) {
            fprintf(stderr, "缺少 dx dy 参数\n");
            print_help_transform();
            mat_release(&src);
            return -1;
        }
        int dx = atoi(argv[1]);
        int dy = atoi(argv[2]);
        int fill = 0;
        if (argc >= 4) {
            fill = atoi(argv[3]);
        }
        dst = bmp_translate(src, NULL, dx, dy, fill);
    } else if (STREQ(op, "flip")) {
        if (argc < 2) {
            fprintf(stderr, "缺少 flip_code 参数\n");
            print_help_transform();
            mat_release(&src);
            return -1;
        }
        int code = flip_code_from_str(argv[1]);
        dst = bmp_flip(src, NULL, code);
    } else {
        fprintf(stderr, "未知变换操作: %s\n", op);
        print_help_transform();
        mat_release(&src);
        return -1;
    }

    if (!dst) {
        fprintf(stderr, "几何变换执行失败\n");
        mat_release(&src);
        return -1;
    }

    save_bmp_or_die(out_path, dst);
    mat_release(&src);
    mat_release(&dst);
    return 0;
}

/* ------------------------ 主入口 ------------------------ */

int main(int argc, char** argv) {
    if (argc < 2) {
        print_global_help();
        return 0;
    }

    const char* category = argv[1];

    /* 特殊的 help 子命令 */
    if (STREQ(category, "help")) {
        if (argc < 3) {
            print_global_help();
            return 0;
        }
        const char* sub = argv[2];
        if (STREQ(sub, "enhance"))      print_help_enhance();
        else if (STREQ(sub, "filter"))  print_help_filter();
        else if (STREQ(sub, "edge"))    print_help_edge();
        else if (STREQ(sub, "morph"))   print_help_morph();
        else if (STREQ(sub, "transform")) print_help_transform();
        else print_global_help();
        return 0;
    }

    /* category 之后的参数（operation + 其余参数） */
    int sub_argc = argc - 2;
    char** sub_argv = argv + 2;

    if (STREQ(category, "enhance")) {
        return cmd_enhance(sub_argc, sub_argv);
    } else if (STREQ(category, "filter")) {
        return cmd_filter(sub_argc, sub_argv);
    } else if (STREQ(category, "edge")) {
        return cmd_edge(sub_argc, sub_argv);
    } else if (STREQ(category, "morph")) {
        return cmd_morph(sub_argc, sub_argv);
    } else if (STREQ(category, "transform")) {
        return cmd_transform(sub_argc, sub_argv);
    } else {
        fprintf(stderr, "未知类别: %s\n\n", category);
        print_global_help();
        return -1;
    }
}


