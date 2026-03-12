# 编译器设置
CC = gcc
CFLAGS = -Wall -Wextra -g -I./mat -I./bmp_io -I./algorithm/include
LDFLAGS = -lm

# 目录定义
SRC_DIR = .
MAT_DIR = ./mat
BMP_IO_DIR = ./bmp_io
ALGO_DIR = ./algorithm
TEST_DIR = ./test
TOOL_DIR = ./tool
BIN_DIR = ./bin
BUILD_DIR = ./build

# 源文件
MAT_SRCS = $(wildcard $(MAT_DIR)/*.c)
BMP_IO_SRCS = $(wildcard $(BMP_IO_DIR)/*.c)
ALGO_SRCS = $(wildcard $(ALGO_DIR)/src/*.c)
ALGO_INC = -I$(ALGO_DIR)/include

# 库文件
LIB_SRCS = $(MAT_SRCS) $(BMP_IO_SRCS) $(ALGO_SRCS)
LIB_OBJS = $(patsubst %.c, $(BUILD_DIR)/%.o, $(notdir $(LIB_SRCS)))
LIB_NAME = libimageproc.a
LIB_TARGET = $(BUILD_DIR)/$(LIB_NAME)

# 默认目标
all: dirs lib tests tools

# 创建必要的目录
dirs:
	@mkdir -p $(BUILD_DIR)
	@mkdir -p $(BIN_DIR)

# 编译库文件
$(BUILD_DIR)/%.o: $(MAT_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: $(BMP_IO_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: $(ALGO_DIR)/src/%.c
	$(CC) $(CFLAGS) $(ALGO_INC) -c $< -o $@

# 创建静态库
$(LIB_TARGET): $(LIB_OBJS)
	ar rcs $@ $^

# 测试程序规则
$(BIN_DIR)/edge_test: $(TEST_DIR)/edge_test/edge_test.c $(LIB_TARGET)
	$(CC) $(CFLAGS) $(ALGO_INC) $< -L$(BUILD_DIR) -limageproc $(LDFLAGS) -o $@

$(BIN_DIR)/enhance_test: $(TEST_DIR)/enhance_test/equlize_hist_test.c $(LIB_TARGET)
	$(CC) $(CFLAGS) $(ALGO_INC) $< -L$(BUILD_DIR) -limageproc $(LDFLAGS) -o $@

$(BIN_DIR)/filter_test: $(TEST_DIR)/filter_test/filter_test.c $(LIB_TARGET)
	$(CC) $(CFLAGS) $(ALGO_INC) $< -L$(BUILD_DIR) -limageproc $(LDFLAGS) -o $@

$(BIN_DIR)/io_test: $(TEST_DIR)/io_test/io_test.c $(LIB_TARGET)
	$(CC) $(CFLAGS) $(ALGO_INC) $< -L$(BUILD_DIR) -limageproc $(LDFLAGS) -o $@

$(BIN_DIR)/morphology_test: $(TEST_DIR)/morphology_test/morphology_test.c $(LIB_TARGET)
	$(CC) $(CFLAGS) $(ALGO_INC) $< -L$(BUILD_DIR) -limageproc $(LDFLAGS) -o $@

# 工具程序
$(BIN_DIR)/bmp_tool: $(TOOL_DIR)/bmp_tool.c $(LIB_TARGET)
	$(CC) $(CFLAGS) $(ALGO_INC) $< -L$(BUILD_DIR) -limageproc $(LDFLAGS) -o $@

# 构建库
lib: $(LIB_TARGET)

# 构建所有测试
tests: $(BIN_DIR)/edge_test $(BIN_DIR)/enhance_test $(BIN_DIR)/filter_test \
       $(BIN_DIR)/io_test $(BIN_DIR)/morphology_test

# 构建所有工具
tools: $(BIN_DIR)/bmp_tool

# 清理
clean:
	rm -rf $(BUILD_DIR)/* $(BIN_DIR)/*

# 运行所有测试
run-tests: tests
	@for test in $(BIN_DIR)/*_test; do \
		if [ -f "$$test" ]; then \
			echo "Running $$test..."; \
			$$test; \
		fi \
	done

# 安装（可选）
PREFIX = /usr/local
install: all
	@mkdir -p $(PREFIX)/bin
	@cp $(BIN_DIR)/bmp_tool $(PREFIX)/bin/
	@mkdir -p $(PREFIX)/lib
	@cp $(LIB_TARGET) $(PREFIX)/lib/
	@mkdir -p $(PREFIX)/include/imageproc
	@cp $(MAT_DIR)/*.h $(PREFIX)/include/imageproc/
	@cp $(BMP_IO_DIR)/*.h $(PREFIX)/include/imageproc/
	@cp $(ALGO_DIR)/include/*.h $(PREFIX)/include/imageproc/

# 显示目录结构
show:
	@echo "Test programs:"
	@echo "  edge_test (test/edge_test/edge_test.c)"
	@echo "  enhance_test (test/enhance_test/equlize_hist_test.c)"
	@echo "  filter_test (test/filter_test/filter_test.c)"
	@echo "  io_test (test/io_test/io_test.c)"
	@echo "  morphology_test (test/morphology_test/morphology_test.c)"
	@echo "Tool programs:"
	@echo "  bmp_tool (tool/bmp_tool.c)"

.PHONY: all dirs lib tests tools clean run-tests install show

# 依赖关系（可选）
-include $(BUILD_DIR)/*.d

# 生成依赖文件
$(BUILD_DIR)/%.d: $(MAT_DIR)/%.c
	@set -e; rm -f $@; \
	$(CC) -MM $(CFLAGS) $< > $@.$$$$; \
	sed 's,\($*\)\.o[ :]*,$(BUILD_DIR)/\1.o $@ : ,g' < $@.$$$$ > $@; \
	rm -f $@.$$$$

$(BUILD_DIR)/%.d: $(BMP_IO_DIR)/%.c
	@set -e; rm -f $@; \
	$(CC) -MM $(CFLAGS) $< > $@.$$$$; \
	sed 's,\($*\)\.o[ :]*,$(BUILD_DIR)/\1.o $@ : ,g' < $@.$$$$ > $@; \
	rm -f $@.$$$$

$(BUILD_DIR)/%.d: $(ALGO_DIR)/src/%.c
	@set -e; rm -f $@; \
	$(CC) -MM $(CFLAGS) $(ALGO_INC) $< > $@.$$$$; \
	sed 's,\($*\)\.o[ :]*,$(BUILD_DIR)/\1.o $@ : ,g' < $@.$$$$ > $@; \
	rm -f $@.$$$$