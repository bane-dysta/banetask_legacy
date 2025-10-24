# 简单的Makefile（如果不想使用CMake）

CXX = g++
CXXFLAGS = -std=c++17 -Wall -O2
LIBS = -lyaml-cpp

# 静态编译标志
STATIC_FLAGS = -static -static-libgcc -static-libstdc++
STATIC_LIBS = -lyaml-cpp -lpthread

TARGET = var
TARGET_DYNAMIC = var-dynamic
SOURCE = var.cpp

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(CXX) $(CXXFLAGS) $(STATIC_FLAGS) -o $(TARGET) $(SOURCE) $(STATIC_LIBS)

# 编译动态版本
dynamic: $(TARGET_DYNAMIC)

$(TARGET_DYNAMIC): $(SOURCE)
	$(CXX) $(CXXFLAGS) -o $(TARGET_DYNAMIC) $(SOURCE) $(LIBS)

# 编译完全静态版本（包括 glibc）
static: $(TARGET)

clean:
	rm -f $(TARGET) $(TARGET_DYNAMIC)

install: $(TARGET)
	install -m 755 $(TARGET) /usr/local/bin/

install-static: $(TARGET)
	install -m 755 $(TARGET) /usr/local/bin/var

install-dynamic: $(TARGET_DYNAMIC)
	install -m 755 $(TARGET_DYNAMIC) /usr/local/bin/var-dynamic

uninstall:
	rm -f /usr/local/bin/$(TARGET) /usr/local/bin/var-dynamic

.PHONY: all static dynamic clean install install-static install-dynamic uninstall