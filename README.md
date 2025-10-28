# BaneTask v2.0.0 - 量子化学任务控制系统

## 简介

BaneTask 是一个强大的量子化学任务控制系统，专为简化和管理复杂的量子化学计算工作流程而设计。它支持 Gaussian、ORCA 等多种量子化学程序，提供灵活的任务定义、自动化处理和结果归档功能。

## 主要特性

- 🧬 **多程序支持**: 支持 Gaussian、ORCA 等主流量子化学程序
- 📝 **灵活的任务定义**: 使用简洁的 .bt 文件格式定义计算任务
- 🔄 **自动化工作流**: 自动处理任务依赖、文件转换和结果分析
- 📊 **结果归档**: 自动整理和归档计算结果
- 🛠️ **模板系统**: 提供丰富的任务模板，快速创建常用计算类型
- 📦 **项目管理**: 支持批处理模式，轻松管理多个分子计算

## 安装

### 系统要求

- Linux 系统 (推荐 Ubuntu 18.04+)
- CMake 3.10+
- C++17 编译器 (GCC 7+ 或 Clang 5+)
- 量子化学程序 (Gaussian, ORCA 等)

### 编译安装

```bash
# 克隆仓库
git clone https://gitee.com/bane-dysta/banetask2.git
cd banetask2

# 创建构建目录
mkdir build && cd build

# 配置和编译
cmake ..
make -j4

# 安装 (可选)
sudo make install
```

## 快速开始

### 1. 创建测试文件

```bash
# 创建测试示例
btask -t
```

这将创建一个 `simple/` 目录，包含示例的 .bt 文件和几何结构文件。

### 2. 运行计算

```bash
# 处理任务文件
banetask simple/test_simple.bt
```

## .bt 文件语法详解

.bt 文件是 BaneTask 的核心配置文件，使用简洁的语法定义计算任务。

### 基本结构

```yaml
# 文件头部元数据
title: 任务名称
molecule_id: 1
smiles: CCO  # 分子的SMILES表达式
InChi: InChI=1S/C2H6O/c1-2-3/h3H,2H2,1H3
task_aim: 计算目标描述

# 全局变量定义
define: 
  calc_level: B3LYP
  basis_set: 6-31G(d)
  solvent: water

# 任务块定义
$任务名称
    %source 几何结构来源
    %keywords 计算关键词
    %process 后处理命令
    %archive 归档设置
```

### 任务块语法

每个任务块以 `$` 开头，包含以下指令：

#### %source - 几何结构来源
```yaml
%source origin          # 使用原始输入文件
%source 任务名          # 使用指定任务的输出
%source 任务名 guess    # 使用指定任务的几何和波函数
%source xyz=文件路径    # 使用指定xyz文件
%source restart         # 重启计算
```

#### %keywords - 计算关键词
```yaml
%keywords "opt freq B3LYP/6-31G(d) scrf=(SMD,solvent=water)"
%keywords "sp [calc_level]/[basis_set] scrf=(solvent=[solvent])"
```

#### %process - 后处理命令
```yaml
%process
    scripts fchk        # 转换checkpoint文件
    multiwfn [inputname].fchk iri
    analysis nimag      # 检查虚频
    echo "完成" > status.txt
```

#### %archive - 归档设置
```yaml
%archive
    strucid opt         # 结构ID
    properties {log_file,fchk_file}  # 要归档的文件
```

#### %mod - 修改分子参数
```yaml
%mod
    spin 3              # 修改自旋多重度
    charge 1            # 修改电荷
```

#### %program - 指定程序类型
```yaml
%program gaussian      # 默认，Gaussian程序
%program orca          # ORCA程序
%program other         # 其他程序
%program script        # 脚本程序
```

#### %extrakeywords - 额外关键词 (ORCA)
```yaml
%extrakeywords
%maxcore 2000
%pal nprocs 4 end
%tddft
  nroots 5
  dosoc true
end
    end exkwd
```

### 变量系统

使用 `[变量名]` 语法引用变量：

```yaml
define:
  func: B3LYP
  basis: 6-31G(d)
  solvent: water

$opt
    %keywords "opt freq [func]/[basis] scrf=(solvent=[solvent])"
```

### 系统变量

- `[inputname]`: 输入文件名 (任务名_原始文件名)
- `[taskname]`: 任务名
- `[rootname]`: 根文件名
- `[originname]`: 原始文件名

## 使用示例

### 基本几何优化和频率计算

```yaml
title: 甲醇优化
molecule_id: 1
smiles: CO
define:
  func: B3LYP
  basis: 6-31G(d)
  solvent: water

$opt
    %source origin
    %keywords "opt freq [func]/[basis] scrf=(SMD,solvent=[solvent])"
    %archive
        strucid opt
        properties {log_file,fchk_file}
```

### 单点能量计算

```yaml
$sp
    %source opt guess
    %keywords "sp [func]/[basis] scrf=(SMD,solvent=[solvent]) pop=full"
    %process
        scripts fchk
        multiwfn [inputname].fchk esp
    %archive
        strucid 1
        properties {log_file}
```

### ORCA 自旋轨道耦合计算

```yaml
$soc
    %program orca
    %source opt
    %keywords "wb97x-d3 def2-svp tightSCF RIJCOSX def2/J SMD(water)"
    %extrakeywords
%maxcore 2000
%pal nprocs 4 end
%tddft
  nroots 5
  dosoc true
  printlevel 3
end
    end exkwd
    %process
        scripts fgbw
        scripts soc
    %archive
        strucid 1
        properties {log_file,png_file}
```

## 命令行工具

### banetask - 主程序

```bash
# 基本用法
banetask [选项] [任务文件路径]

# 选项
-h, --help      显示帮助信息
-v, --version   显示版本信息
-l, --log       指定日志文件路径
-d, --debug     启用调试日志

# 示例
banetask simple/test_simple.bt
banetask -d -l /tmp/banetask.log .
```

### btask - 辅助工具

```bash
# 创建测试文件
btask -t

# 项目批处理模式
btask -b

# 项目更新模式
btask -u

# 模板管理
btask -l                    # 列出模板
btask -c                    # 按分类列出模板
btask -i                    # 交互式模板选择
btask -m opt freq           # 合并模板

# 重置任务状态
btask -r
```

## 项目管理

### 批处理模式

```bash
# 创建项目
btask -b
# 输入项目名，选择模板和几何文件
# 系统会创建项目目录结构
```

### 更新模式

```bash
# 在项目目录中更新任务
btask -u
# 选择要操作的任务块
# 选择操作类型：更新配置或执行脚本
```

## 配置

### 环境变量

```bash
# 任务搜索路径
export BANETASK_TASK_PATH=$HOME/AutoCalc/tasks

# 日志输出路径
export BANETASK_LOG_PATH=$HOME/AutoCalc/tasks

# 模板路径
export BANETASK_TEMPLATE_PATH=/path/to/templates

# 脚本路径
export BANETASK_SCRIPTS_PATH=/path/to/scripts

# ORCA模板路径
export BANETASK_ORCA_TEMPLATES_PATH=/path/to/orca/templates

# 其他程序模板路径
export BANETASK_OTHER_TEMPLATES_PATH=/path/to/other/templates

# Multiwfn示例路径
export BANETASK_WFN_EXAMPLES_PATH=/path/to/multiwfn/examples

# 外部脚本路径
export BANETASK_EXTERNAL_SCRIPTS_PATH=/path/to/external/scripts
```

### 配置文件

创建 `banetask.conf` 文件：

```ini
BANETASK_TASK_PATH=$HOME/AutoCalc/tasks
BANETASK_LOG_PATH=$HOME/AutoCalc/tasks
BANETASK_TEMPLATE_PATH=/path/to/templates
BANETASK_SCRIPTS_PATH=/path/to/scripts
BANETASK_ORCA_TEMPLATES_PATH=/path/to/orca/templates
BANETASK_OTHER_TEMPLATES_PATH=/path/to/other/templates
BANETASK_WFN_EXAMPLES_PATH=/path/to/multiwfn/examples
BANETASK_EXTERNAL_SCRIPTS_PATH=/path/to/external/scripts
```

## 模板系统

BaneTask 提供丰富的任务模板，位于 `conf/bt_templates/` 目录：

### 模板分类

- **optimization/**: 几何优化相关模板
- **energy/**: 能量计算相关模板
- **wfn-analysis/**: 波函数分析模板
- **rate/**: 反应速率计算模板

### 使用模板

```bash
# 交互式选择模板
btask -i

# 合并多个模板
btask -m opt freq

# 列出所有模板
btask -l

# 按分类列出模板
btask -c
```

## 高级功能

### 任务依赖

BaneTask 自动处理任务依赖关系：

```yaml
$opt
    %source origin
    %keywords "opt freq B3LYP/6-31G(d)"

$sp
    %source opt guess  # 依赖opt任务，使用其几何和波函数
    %keywords "sp B3LYP/6-31G(d)"
```

### 波函数初猜

```yaml
$sp
    %source opt guess  # 使用opt任务的波函数作为初猜
    %keywords "sp B3LYP/6-31G(d)"
```

### 文件转换

```yaml
%process
    scripts fchk        # Gaussian checkpoint -> fchk
    scripts fgbw        # ORCA gbw文件处理
    multiwfn [inputname].fchk iri  # 波函数分析
```

### 结果归档

```yaml
%archive
    strucid opt         # 结构标识符
    properties {log_file,fchk_file,png_file}  # 要归档的文件类型
```

## 故障排除

### 常见问题

1. **找不到输入文件**
   - 确保几何文件 (.xyz, .gjf, .com, .log) 与 .bt 文件在同一目录
   - 检查文件名是否匹配

2. **任务依赖失败**
   - 确保依赖任务已完成计算
   - 检查日志文件是否包含 "Normal termination"

3. **模板加载失败**
   - 检查 `BANETASK_TEMPLATE_PATH` 环境变量
   - 确保模板文件格式正确

### 调试模式

```bash
# 启用调试日志
banetask -d -l debug.log task.bt
```

## 贡献

欢迎贡献代码、报告问题或提出建议！

- 项目地址: https://gitee.com/bane-dysta/banetask2
- 问题反馈: 通过 Gitee Issues 提交

## 更新日志

### v2.0.0
- 全新的 .bt 文件格式
- 支持 ORCA 程序
- 改进的模板系统
- 增强的项目管理功能
- 更好的错误处理和日志系统

---

**作者**: Bane Dysta  
**版本**: 2.0.0  

