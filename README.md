# BMP图像处理库

一个轻量级、高性能的BMP 24位图像处理库，使用C语言实现，提供类似OpenCV的Mat矩阵接口。

## 项目结构

```
block/
├── mat/              # Mat矩阵核心模块
├── bmp_io/           # BMP文件读写模块
├── algorithm/         # 图像处理算法模块
│   ├── enhance/      # 图像增强
│   ├── filter/       # 图像滤波
│   ├── edge/         # 边缘检测
│   ├── morphology/   # 形态学操作
│   └── transform/   # 几何变换
├── tool/             # 命令行工具
└── test/             # 测试程序
```

## 特性

- ✅ **专精BMP 24位格式**：针对BMP 24位图像深度优化
- ✅ **通用接口设计**：预留扩展接口，未来可支持更多格式
- ✅ **高性能**：内存连续存储，优化缓存访问
- ✅ **引用计数**：支持浅拷贝和ROI，避免不必要的内存复制
- ✅ **完整算法库**：包含增强、滤波、边缘检测、形态学、几何变换等算法
- ✅ **命令行工具**：类似ffmpeg的命令行接口

## 快速开始

### 编译

```bash
cd block
mkdir build
cd build
cmake ..
make
```

### 使用示例

```c
#include "bmp_io/bmp_io.h"
#include "algorithm/include/enhance.h"

int main() {
    // 读取图像
    Mat* img = bmp_read("input.bmp", NULL);
    
    // 直方图均衡化
    Mat* enhanced = bmp_equalize_hist(img, NULL);
    
    // 保存图像
    bmp_write("output.bmp", enhanced, NULL);
    
    // 释放内存
    mat_release(&img);
    mat_release(&enhanced);
    
    return 0;
}
```

### 命令行工具

```bash
# 直方图均衡化
bmp_tool enhance equalize_hist -i input.bmp -o output.bmp

# 高斯模糊
bmp_tool filter gaussian 5 1.0 -i input.bmp -o output.bmp
```

## 模块文档

- [Mat矩阵核心模块](mat/README.md) - 核心数据结构和使用方法
- [BMP IO模块](bmp_io/README.md) - 文件读写接口
- [算法模块](algorithm/README.md) - 所有图像处理算法
- [命令行工具](tool/README.md) - bmp_tool使用说明

## 支持的算法

### 图像增强 (9种)
- 直方图均衡化
- Gamma校正
- 对比度调整
- 亮度调整
- 对数变换
- 幂次变换
- 分段线性变换
- 自适应直方图均衡化 (CLAHE)
- 对比度和亮度同时调整

### 图像滤波 (4种)
- 均值滤波
- 高斯滤波
- 中值滤波
- 锐化滤波

### 边缘检测 (3种)
- Sobel边缘检测
- Canny边缘检测
- Laplacian边缘检测

### 形态学操作 (7种)
- 腐蚀
- 膨胀
- 开运算
- 闭运算
- 形态学梯度
- 顶帽运算
- 黑帽运算

### 几何变换 (4种)
- 缩放（最近邻/双线性插值）
- 旋转（任意角度）
- 平移
- 翻转（水平/垂直/组合）

## 系统要求

- C11编译器 (GCC/Clang/MSVC)
- CMake 3.15+
- 数学库 (libm)
