# bmp_tool 使用说明

`bmp_tool` 是基于本工程图像处理库实现的命令行工具，风格参考 ffmpeg：

```bash
bmp_tool <category> <operation> [params...] -i <input.bmp> -o <output.bmp>
```

支持的类别与操作如下。

## 1. 图像增强 (enhance)

```bash
# 直方图均衡化
bmp_tool enhance equalize_hist -i in.bmp -o out.bmp

# Gamma 校正（gamma=0.5）
bmp_tool enhance gamma 0.5 -i in.bmp -o out.bmp

# 仅调整对比度（>1 增强，0~1 降低）
bmp_tool enhance contrast 1.2 -i in.bmp -o out.bmp

# 仅调整亮度（正数变亮，负数变暗）
bmp_tool enhance brightness 30 -i in.bmp -o out.bmp

# 同时调整对比度和亮度
bmp_tool enhance cb 1.2 15 -i in.bmp -o out.bmp

# 对数变换（c<=0 时自动选择合适系数）
bmp_tool enhance log 0 -i in.bmp -o out.bmp

# 幂次变换
bmp_tool enhance power 1.0 0.8 -i in.bmp -o out.bmp

# 分段线性拉伸
bmp_tool enhance piecewise 50 20 180 230 -i in.bmp -o out.bmp

# CLAHE 自适应直方图均衡化
bmp_tool enhance clahe 16 2.0 -i in.bmp -o out.bmp
```

## 2. 图像滤波 (filter)

```bash
# 均值滤波
bmp_tool filter blur 5 -i in.bmp -o out.bmp

# 高斯滤波
bmp_tool filter gaussian 5 1.0 -i in.bmp -o out.bmp

# 中值滤波
bmp_tool filter median 5 -i in.bmp -o out.bmp

# 锐化
bmp_tool filter sharpen 1.0 -i in.bmp -o out.bmp
```

## 3. 边缘检测 (edge)

```bash
# Sobel 边缘，dir: 0=X,1=Y,2=组合
bmp_tool edge sobel 2 -i in.bmp -o out.bmp

# Canny 边缘
bmp_tool edge canny 50 150 -i in.bmp -o out.bmp

# Laplacian 边缘
bmp_tool edge laplacian -i in.bmp -o out.bmp
```

## 4. 形态学操作 (morph)

```bash
# 腐蚀 / 膨胀 / 开闭运算
bmp_tool morph erode 3   -i in.bmp -o out_erode.bmp
bmp_tool morph dilate 3  -i in.bmp -o out_dilate.bmp
bmp_tool morph open 3    -i in.bmp -o out_open.bmp
bmp_tool morph close 3   -i in.bmp -o out_close.bmp

# 梯度 / 顶帽 / 黑帽
bmp_tool morph gradient 3  -i in.bmp -o out_grad.bmp
bmp_tool morph tophat 3    -i in.bmp -o out_tophat.bmp
bmp_tool morph blackhat 3  -i in.bmp -o out_blackhat.bmp
```

## 5. 几何变换 (transform)

```bash
# 缩放到 640x480，双线性插值
bmp_tool transform resize 640 480 bilinear -i in.bmp -o out_resize.bmp

# 旋转 30 度
bmp_tool transform rotate 30 bilinear -i in.bmp -o out_rotate.bmp

# 平移 (dx=50, dy=30)，空白处填 0
bmp_tool transform translate 50 30 0 -i in.bmp -o out_translate.bmp

# 翻转：h 水平，v 垂直，hv 水平+垂直
bmp_tool transform flip h -i in.bmp -o out_flip.bmp
```

## 6. 帮助命令

```bash
# 总体帮助
bmp_tool
bmp_tool help

# 查看某个类别的详细帮助
bmp_tool help enhance
bmp_tool help filter
...
```




