# Makefile for baneov project

# 编译器设置
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -static
INCLUDES = -I../../lib/include
LDFLAGS = -L../../lib/libbane -static
# gcc8.5 要加-lstdc++fs
LIBS = -lbane -static-libgcc -static-libstdc++

# 目录设置
SRCDIR = src
BUILDDIR = build
OBJDIR = $(BUILDDIR)/baneov_obj

# 源文件和目标文件
SOURCES = $(SRCDIR)/main.cpp $(SRCDIR)/orb_config_generator.cpp
OBJECTS = $(SOURCES:$(SRCDIR)/%.cpp=$(OBJDIR)/%.o)
TARGET = $(BUILDDIR)/baneov

# 默认目标
all: $(TARGET)

# 创建目标文件
$(TARGET): $(OBJECTS) | $(BUILDDIR)
	$(CXX) $(OBJECTS) $(LDFLAGS) $(LIBS) -o $@

# 编译源文件
$(OBJDIR)/%.o: $(SRCDIR)/%.cpp | $(OBJDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# 创建目录
$(BUILDDIR):
	mkdir -p $(BUILDDIR)

$(OBJDIR):
	mkdir -p $(OBJDIR)

# 清理
clean:
	rm -rf $(BUILDDIR)
	rm -rf $(TARGET)
# 重新编译
rebuild: clean all

# 安装（可选）
install: $(TARGET)
	cp $(TARGET) /usr/local/bin/

# 显示帮助
help:
	@echo "可用的目标:"
	@echo "  all      - 编译项目 (默认)"
	@echo "  clean    - 清理编译文件"
	@echo "  rebuild  - 清理并重新编译"
	@echo "  install  - 安装到系统"
	@echo "  help     - 显示此帮助信息"

# 声明伪目标
.PHONY: all clean rebuild install help
