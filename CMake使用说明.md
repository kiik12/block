## 一、工程结构与构建目标

本项目采用 CMake 进行多模块统一构建，根目录为 `block/`，主要模块及构建目标如下：

- `mat/`：图像矩阵核心模块，构建静态库 `bmp_core`  
- `bmp_io/`：BMP 图像读写模块，构建静态库 `bmp_io`  
- `algorithm/`：图像处理算法模块（增强、滤波、边缘检测、形态学、几何变换），构建静态库 `bmp_algorithm`  
- `tool/`：命令行工具模块，构建可执行文件 `bmp_tool`  
- `test/`：自测程序模块，构建多个测试可执行文件 `test_io、test_enhance、test_filter、test_edge、test_morphology、test_transform`  

顶层 `CMakeLists.txt` 负责统一配置编译选项、输出目录，并通过 `add_subdirectory` 将各子模块加入构建，无需在子目录单独调用 CMake。

---

## 二、命令行下的 CMake 使用方法

以下示例以 Windows + PowerShell 为例，其他平台（如 Linux）命令完全相同。

### 2.1 第一次配置与编译

```powershell
cd F:\gxc\tian\cursor_project\block

# 1）创建构建目录（与源码分离）
mkdir build
cd build

# 2）生成工程（配置阶段）
cmake ..

# 3）编译（构建所有目标）
cmake --build .
```

成功后，CMake 会在 `build` 目录下生成以下内容：

- `build/lib/`：静态库文件，如 `bmp_core.lib、bmp_io.lib、bmp_algorithm.lib`  
- `build/bin/`：可执行文件，如 `bmp_tool.exe、test_io.exe、test_enhance.exe` 等  

### 2.2 修改代码后的增量编译

当对源代码或头文件进行修改后，只需在 `build` 目录再次执行：

```powershell
cd F:\gxc\tian\cursor_project\block\build
cmake --build .
```

如果修改了顶层或子目录的 `CMakeLists.txt`，一般先重新运行一次：

```powershell
cmake ..
cmake --build .
```

---

## 三、各模块 CMakeLists 的作用说明

### 3.1 顶层 `block/CMakeLists.txt`

- 设置工程名称、C 语言标准（C11）和编译选项；  
- 配置静态库与可执行文件的输出目录（`build/lib`、`build/bin`）；  
- 通过 `add_subdirectory(mat)`、`add_subdirectory(bmp_io)`、`add_subdirectory(algorithm)`、`add_subdirectory(tool)`、`add_subdirectory(test)` 将各模块加入构建；  
- 配置安装与导出（用于后续扩展时可选）。

### 3.2 `mat/CMakeLists.txt`

- 定义静态库目标 `bmp_core`，源文件为 `bmp_core.c`；  
- 对外公开 `bmp_core.h` 头文件路径；  
- 该库被 `bmp_io` 和 `bmp_algorithm` 直接依赖。

### 3.3 `bmp_io/CMakeLists.txt`

- 定义静态库目标 `bmp_io`，源文件为 `bmp_io.c`；  
- 链接 `bmp_core` 库，用于在 `bmp_read/bmp_write` 中操作 `Mat`；  
- 对外公开 `bmp_io.h` 头文件路径。

### 3.4 `algorithm/CMakeLists.txt`

- 使用 `file(GLOB_RECURSE ...)` 收集 `algorithm/src/` 与 `algorithm/include/` 下的所有 `.c/.h` 文件；  
- 定义静态库目标 `bmp_algorithm`，统一封装增强、滤波、边缘检测、形态学和几何变换算法；  
- 链接 `bmp_core` 和 `bmp_io`，使算法库可以直接基于 `Mat` 和 BMP 读写接口工作。

### 3.5 `tool/CMakeLists.txt`

- 定义可执行文件 `bmp_tool`，源文件为 `tool/bmp_tool.c`；  
- 链接 `bmp_algorithm、bmp_io、bmp_core` 以及数学库 `m`；  
- 通过 `target_include_directories` 将 `mat/、bmp_io/、algorithm/include/` 的头文件路径加入搜索路径；  
- 编译完成后在 `build/bin/` 目录生成命令行工具。

### 3.6 `test/CMakeLists.txt` 及子目录

- 顶层 `test/CMakeLists.txt`：  
  - `include(CTest)` 启用 CTest 测试框架；  
  - 通过 `add_subdirectory(io_test)`、`add_subdirectory(enhance_test)` 等加入各测试子模块。
- 各测试子目录（例如 `test/io_test/CMakeLists.txt`）：  
  - 定义对应测试可执行文件（如 `test_io`）；  
  - 链接必要的库（`bmp_core、bmp_io、bmp_algorithm`）；  
  - 在构建后自动拷贝测试数据（`data/` 目录）到可执行文件所在路径；  
  - 使用 `add_test` 将测试注册到 CTest 中。

---

## 四、运行命令行工具与测试程序

### 4.1 运行命令行工具 `bmp_tool`

在 `build/bin` 目录下运行，例如：

```powershell
cd F:\gxc\tian\cursor_project\block\build\bin

# 直方图均衡化
.\bmp_tool enhance equalize_hist -i ..\..\data\bmp\lena.bmp -o lena_eq.bmp

# 高斯滤波（核大小5，sigma=1.0）
.\bmp_tool filter gaussian 5 1.0 -i ..\..\data\bmp\lena.bmp -o lena_gauss.bmp

# Canny 边缘检测
.\bmp_tool edge canny 50 150 -i ..\..\data\bmp\lena.bmp -o lena_canny.bmp
```

更多命令示例详见 `tool/README.md`。

### 4.2 运行自测程序

同样在 `build/bin` 下，例如：

```powershell
cd F:\gxc\tian\cursor_project\block\build\bin

.\test_io.exe             # BMP 读写功能自测
.\test_enhance.exe        # 直方图均衡等增强算法自测
.\test_filter.exe         # 各类滤波算法自测
.\test_edge.exe           # Sobel/Canny/Laplacian 自测
.\test_morphology.exe     # 形态学运算自测
.\test_transform.exe      # 几何变换自测
```

各测试程序会在当前目录生成对应的输出 BMP 文件，用于人工观察处理效果。

### 4.3 使用 CTest 统一运行测试（可选）

在 `build` 目录下执行：

```powershell
cd F:\gxc\tian\cursor_project\block\build
ctest
```

CTest 会自动发现并运行通过 `add_test` 注册的所有自测程序，适合在持续集成或批量验证时使用。

---

## 五、在论文中的使用建议

在毕业设计说明书中，可以将本文件内容概括为“系统开发环境与编译方式”一节，重点说明：

- 本系统使用 CMake 作为跨平台构建工具；  
- 顶层 `CMakeLists.txt` 负责统一配置，子模块通过 `add_subdirectory` 组织；  
- 通过 `cmake ..` + `cmake --build .` 完成一次性构建；  
- 命令行工具和测试程序位于 `build/bin/` 目录，可用于验证和演示图像处理功能。




