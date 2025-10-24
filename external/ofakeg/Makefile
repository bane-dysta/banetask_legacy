# Makefile for OfakeG
# 默认静态编译，支持动态版本

# 编译器设置
FC = gfortran
FFLAGS = -O2 -Wall -Wno-tabs -Wno-unused-dummy-argument -Wno-unused-variable

# 静态编译标志
STATIC_FLAGS = -static -static-libgcc -static-libstdc++

# 目标文件
TARGET = ofakeg
TARGET_DYNAMIC = ofakeg-dynamic
SOURCE = OfakeG.f90

# 默认目标：静态编译
all: $(TARGET)

# 静态版本
$(TARGET): $(SOURCE)
	$(FC) $(FFLAGS) $(STATIC_FLAGS) -o $(TARGET) $(SOURCE)

# 动态版本
dynamic: $(TARGET_DYNAMIC)

$(TARGET_DYNAMIC): $(SOURCE)
	$(FC) $(FFLAGS) -o $(TARGET_DYNAMIC) $(SOURCE)

# 静态版本别名
static: $(TARGET)

# 清理
clean:
	rm -f $(TARGET) $(TARGET_DYNAMIC)

# 安装
install: $(TARGET)
	install -m 755 $(TARGET) /usr/local/bin/

install-static: $(TARGET)
	install -m 755 $(TARGET) /usr/local/bin/ofakeg

install-dynamic: $(TARGET_DYNAMIC)
	install -m 755 $(TARGET_DYNAMIC) /usr/local/bin/ofakeg-dynamic

# 卸载
uninstall:
	rm -f /usr/local/bin/$(TARGET) /usr/local/bin/ofakeg-dynamic

.PHONY: all static dynamic clean install install-static install-dynamic uninstall
