# BaneTask v2.0.1 - 量子化学任务控制系统

## 简介
BaneTask是一个量子化学任务控制系统，为自动化复杂计算工作流设计。内置支持Gaussian、ORCA，提供及任意程序运行方法，用户可以按照需要来自行DIY工作流。

## 安装
- 下载链接：
- 平台：Linux

### 主程序
将二进制文件所在目录加入path:
```bash
export PATH=path/to/banetask/bin:$PATH
```
并在~/.banetask建立配置文件banetask.conf:
```conf
# BaneTask配置文件
BANETASK_BASE_PATH=$HOME/scripts/bin
BANETASK_SCRIPTS_PATH=$HOME/.banetask/scripts
BANETASK_WFN_EXAMPLES_PATH=$HOME/.banetask/multiwfn_templates
BANETASK_OTHER_TEMPLATES_PATH=$HOME/.banetask/other_templates
BANETASK_BANEWFN_PATH=$HOME/.banetask/banewfn
BANETASK_ENVCONF_PATH=$HOME/.banetask/envs
BANETASK_EXTERNAL_SCRIPTS_PATH=$HOME/.banetask/external
BANETASK_TASK_PATH=$HOME/AutoCalc/tasks
BANETASK_LOG_PATH=$HOME/AutoCalc/tasks

# Btask配置
BANETASK_TEMPLATE_PATH=$HOME/.banetask/bt_templates

# 参数
IF_WAIT_FREQ=TRUE
```
测试:
```
banetask -h
```
### 配置量子化学程序环境变量
`BANETASK_ENVCONF_PATH`内有一些conf文件，以g16为例：
```conf
CONF_CORES=32
CONF_MEMORY=96000
SUFFIX=gjf
ENV_SETUP='source "$HOME/apprepo/gaussian/16-hy/scripts/env.sh"
export PGI_FASTMATH_CPU=sandybridge'
RUN_CMD_TEMPLATE='g16 "${ACTUAL_INPUT_FILE}" > "${ACTUAL_INPUT_FILE}"'
```
CONF_CORES：打算让该程序默认以多少核运行
CONF_MEMORY：打算给该程序多少内存
SUFFIX：输入文件后缀名
ENV_SETUP：环境变量，用单引号引住，可以跨行
RUN_CMD_TEMPLATE：同上，`${ACTUAL_INPUT_FILE}`将被替换为实际输入文件，`${ACTUAL_INPUT_FILE}`将被替换为实际输出文件，`${CORES}`将被替换为使用核心数

## 快速开始
提供一个简单的组合计算示例：
```yaml
autorun: true
$opt
    %source origin
    %control 
        totcore 32
        totmem 96000
    %keywords "opt freq B3LYP/6-31G(d) scrf em=gd3bj"

$sp
    %program orca
    %source opt
    %control 
        totcore 32
        totmem 96000
    %keywords "wB97M-V def2-tzvp def2/J RIJCOSX verytightSCF noautostart miniprint defgrid3 SMD(water)"
    %process
        scripts shermo -e [inputname].log -f ../opt/opt_[originname].log
```
含义：
- 首先进行opt任务，以opt freq B3LYP/6-31G(d) scrf em=gd3bj级别计算opt freq；
- 取opt任务结构，进行wB97M-V/def2-tzvp级别单点计算；
- 该计算完成后，执行`BANETASK_SCRIPTS_PATH`目录的shermo.sh；
- 参数中占位符[inputname]将被替换为当前任务输入文件名，[originname]将被替换为原始文件名。

运行完成后，应当能直接在sp目录下找到shermo的热力学数据输出。

## .bt文件(banetask任务控制文件)
控制整个计算流程的文件，需要与结构资源在同一目录且同文件名。比如gibbs.bt需要一个gibbs.xyz在同目录，且gibbs.xyz第二行要以Gaussian风格写入电荷、自旋。bt文件格式将在下文介绍。
### 文件头
yaml风格，以---结尾(可省略)。

```yaml
- autorun: true
```
在工作流文件末尾添加run.sh的执行，将会开始任务循环，即每个任务完成后都会立即开始下一轮任务。

```yaml
define: 
  func: B3LYP
  basis: 6-31g(d)
```
定义占位符。在define部分建立的键值对可以在后文中使用[]的形式使用，类似变量。
```yaml
define:
  func: B3LYP
  basis: 6-31G(d)
  solvent: water

$opt
    %keywords "opt freq [func]/[basis] scrf=(solvent=[solvent])"
```
### 任务块

每个任务块以 `$` 开头，包含以下指令：

#### %source - 结构资源
```yaml
%source origin          # 使用原始配对的输入文件
%source 任务名          # 使用指定任务的输出（仅支持Gaussian和ORCA。若想取自定义程序输出，需要自行用脚本生成fake Gaussian格式）
%source 任务名 guess    # 对于Gaussian任务，添加%oldchk指向旧任务chk文件，并添加guess=read
%source xyz=文件路径    # 使用指定xyz文件作为结构资源
```

#### %program - 指定程序类型
```yaml
%program gaussian      # 默认，Gaussian程序，可省略
%program orca          # ORCA程序
%program script        # 运行脚本
%program other         # 使用模板
```

#### %control - 指定资源
```
%control
    totmem 96000
    totcore 32
```
可以不写，写的话覆盖配置文件值。

#### %keywords - 计算关键词
```yaml
# 对于Gaussian任务，不需要加#，程序会给补
%keywords "opt freq B3LYP/6-31G(d) scrf=(SMD,solvent=water)"
# 对于ORCA任务，不需要加!，程序会给补
%keywords "wB97M-V def2-tzvp def2/J RIJCOSX"
# 对于script，keywords写入的是shebang
%keywords "/bin/csh"
# 对于other，需要以job=xxx的形式引用BANETASK_OTHER_TEMPLATES_PATH目录的模板
%keywords "job=soc func=wb97x-d3 basis=def2-tzvp"
```

#### %extrakeywords - 额外关键词
该块需要以`end exkwd`结尾。对于Gaussian任务，写的是几何坐标后的额外输入:
```yaml
%extrakeywords
    N+1.wfn
end exkwd
```
对于ORCA任务，写的是详细控制
```yaml
%extrakeywords
    %tddft
      nroots 5
      dosoc true
    end
end exkwd
```
对于script，写的是脚本内容
```yaml
%extrakeywords
    $HOME/scripts/fcrun.sh -r --hwhm 0.1 --model AH --dipole FC --coords BOTH
end exkwd
```
对于other，别写，理论上没用

#### %process - 后处理命令

(觉得这部分很详细吗？那就对了，AI写的，我自己敲肯定漏东西)

`%process` 块用于指定计算完成后的后处理命令。这些命令会在 bash 环境中执行，通常用于文件转换、数据分析、结果归档等操作。

**基本语法：**
```yaml
%process
    command1
    command2
    ...
```

**执行时机：**
- 所有命令在任务输出目录中执行
- 计算程序运行完成后自动执行
- 命令被写入 `comd` 脚本文件中

**占位符系统：**
支持以下占位符，运行时会被自动替换：
- `[inputname]`: 输入文件名（无后缀，格式：任务名_原始文件名）
- `[taskname]`: 当前任务名
- `[originname]`: 原始文件名（无后缀）

**示例：**
```yaml
%process
    scripts fchk
    mkdir -p ../Results/conceptDFT
    banedata -x
    cp last_[inputname].xyz ../Results/conceptDFT
```
占位符会被自动展开，例如 `[inputname]` 会变成 `opt_methanol`（假设任务名为 opt，原始文件为 methanol.xyz）。

**特殊命令处理器：**
系统内置了几个特殊命令，提供高级功能：

##### 1. `scripts` - 执行脚本
调用 `BANETASK_SCRIPTS_PATH` 目录下的脚本文件。
```yaml
%process
    scripts fchk              # 执行 $BANETASK_SCRIPTS_PATH/fchk.sh
    scripts shermo -e [inputname].log -f ../opt/opt_[originname].log  # 带参数
```
实际执行时，会将`tasker_scripts`export为`BANETASK_SCRIPTS_PATH`，并执行
```bash
bash "$tasker_scripts/fchk.sh"
bash "$tasker_scripts/shermo.sh" -e opt_methanol.log -f ../opt/opt_methanol.log
```

##### 2. `multiwfn` / `Multiwfn` - Multiwfn 波函数分析
调用 Multiwfn 进行波函数分析，自动从模板目录复制模板文件。
```yaml
%process
    multiwfn [inputname].fchk esp        # 使用 esp 模板
```
实际执行时，会将`wfn_examples`export为`BANETASK_WFN_EXAMPLES_PATH`，并执行
```bash
cp "$wfn_examples/esp.txt" "./esp.txt"
Multiwfn "./opt_methanol.fchk" < "esp.txt" > "mw_esp_out.txt"
```

##### 3. `banewfn` - 波函数文件处理
调用子程序 banewfn 处理波函数文件。该程序的介绍见后文，你可以将本程序理解为一个multiwfn命令生成器，套了个壳帮你跑Multiwfn。
```yaml
%process
    banewfn N.wfn [inputname].fchk
```
实际执行：
```bash
if [ -f "N.wfn" ]; then
    banewfn "N.wfn" "opt_methanol.fchk"
else
    banewfn "$BANETASK_BANEWFN_PATH/N.wfn" "opt_methanol.fchk"
fi
```

##### 4. `copy` - 通配符复制
脑抽了想出来的命令，具体来说就是在第一个参数前面加*.然后执行cp
```yaml
%process
    copy log ../Results       # 复制所有 .log 文件
    copy fchk ../Archive      # 复制所有 .fchk 文件
```
实际执行：
```bash
cp -r *.log ../Results
cp -r *.fchk ../Archive
```

##### 5. `benv` - 加载程序环境
从环境配置文件加载程序环境变量。
```yaml
%process
    benv g16                 # 加载 gaussian16 环境
```
实际执行：从 `BANETASK_ENVCONF_PATH`/g16.conf 读取 `ENV_SETUP` ，并写入comd。

**原生 shell 命令：**
除特殊命令外，可直接写 shell 命令，会被原样挪到comd里：
```yaml
%process
    mkdir -p ../Results
    cp *.fchk ../Results/
    ls -lh *.log | head -5
```
占位符同样可用：
```yaml
%process
    mv [inputname].log [inputname]_backup.log
    grep "SCF Done" [inputname].log
```

**多行命令：**
支持多行命令，每行独立执行：
```yaml
%process
    # Gaussian -> fchk 转换
    scripts fchk
    # 创建结果目录
    mkdir -p ../Results/conceptDFT
    # 提取波函数
    banewfn N.wfn [inputname].fchk
    # 保存结果
    cp N.wfn ../Results/conceptDFT/
```

#### %preprocess - 前处理命令
跟%process基本一致，区别是执行时机。%preprocess会写入pre_comd，%process会写入comd，而workflow脚本会先写入pre_comd，再写入QM计算命令，再写入comd。

#### %mod - 修改电荷与自旋
```yaml
%mod
    spin 3              # 自旋改为3
    charge 1            # 电荷改为1
```
也可以加减运算
```yaml
%mod
    spin add 1          # 自旋+1
    charge subtract 1   # 电荷-1
```

## .bwrk文件（工作流文件）
banetask为每个任务分别生成的工作流文件。yaml文件头定义了本任务的资源需求：
```
prog: orca
nprocs: 30
maxcore: 3000
---
```
后面是本任务的完整脚本。如果开了autorun，run.sh将会把该文件转换成作业调度系统脚本并提交。

## 使用示例
以一个完整的荧光量子产率速率计算工作流为例
```
define:
  DFT-D: em=gd3bj
  bset: def2svp
  func: CAM-B3LYP
  scrf: scrf

$opt
    %source origin
    %keywords "opt freq [func]/[bset] [scrf] [DFT-D]"
    %process
        scripts fchk
        mkdir -p ../FCclasses
        cp [inputname].log ../FCclasses
        cp [inputname].fchk ../FCclasses
    %archive
        strucid opt

$td
    %source opt
    %keywords "opt freq td [func]/[bset] [scrf] [DFT-D]"
    %process
        scripts fchk
        mkdir -p ../FCclasses
        cp [inputname].log ../FCclasses
        cp [inputname].fchk ../FCclasses
    %archive
        strucid td

$FCclasses
    %program script
    %source opt,td
    %preprocess
        benv fc
    %keywords "/bin/bash"
    %extrakeywords
        $HOME/scripts/fcrun.sh -r --hwhm 0.1 --model AH --dipole FC --coords BOTH
    end exkwd
    %process
        scripts fchk -u
        scripts huang-rhys
```
提交第一个任务后，就可以回宿舍睡觉等着第二天在FCclasses文件夹看结果了~

## 命令行工具

### banetask - 主程序
banetask直接运行时，会在`BANETASK_TASK_PATH`检索配对的任务文件并进行处理。可以跟一个路径或具体的文件，要求banetask只处理某个任务/文件。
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
```
> 同时，能接受文件参数也就意味着可以使用shebang把.bt文件变成可执行脚本😸虽然没啥用就是了
> 以后倒是可以考虑下往这方面开发

### btask - 辅助工具

- -t 创建测试文件

```bash
# 会在当前目录生成一个test，里面有一些垃圾，是作者测试用的
btask -t
```

- -b 批处理

```bash
# 对当前目录下的*.bt *.xyz，在BANETASK_TASK_PATH创建一个工作目录，生成如下文件结构：
/root/AutoCalc/tasks/123
├── 1
│   ├── 1.bt -> ../123.projbt
│   └── 1.xyz
├── 123.projbt
└── 2
    ├── 2.bt -> ../123.projbt
    └── 2.xyz
# 这种项目结构编辑projbt文件即可同步更改所有子bt文件，且与btask -u有联动效果
```

- -u 项目批处理

  对上述项目结构，选择projbt文件中的某几个块，可以重置对应块的完成状态并重新执行banetask。也可以在对应目录执行一些脚本。

- i 生成bt文件
```bash
# 进入交互模式，可以按照提示操作，把想合并的模板文件合起来生成bt文件
已选择的模板 (0):
  (无)

可用模板 (1/28):
→   deltaEST (energy) [变量: 7]
    emi (energy) [变量: 7]
    abs (energy) [变量: 7]
    HighLevel-spectrum (energy) [变量: 4]
    ...
  ↓ 还有更多项目

操作说明:
  ↑/↓  移动光标
  Space 选择/取消模板
  Enter 预览已选模板
  v     设置变量
  t     选择变量模板
  g     生成任务文件
  q     退出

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

# 其他程序模板路径
export BANETASK_OTHER_TEMPLATES_PATH=/path/to/other/templates

# Multiwfn示例路径
export BANETASK_WFN_EXAMPLES_PATH=/path/to/multiwfn/examples

# 外部脚本路径
export BANETASK_EXTERNAL_SCRIPTS_PATH=/path/to/external/scripts
```

### 配置文件

创建 `banetask.conf` 文件：

```conf
BANETASK_TASK_PATH=$HOME/AutoCalc/tasks
BANETASK_LOG_PATH=$HOME/AutoCalc/tasks
BANETASK_TEMPLATE_PATH=/path/to/templates
BANETASK_SCRIPTS_PATH=/path/to/scripts
BANETASK_OTHER_TEMPLATES_PATH=/path/to/other/templates
BANETASK_WFN_EXAMPLES_PATH=/path/to/multiwfn/examples
BANETASK_EXTERNAL_SCRIPTS_PATH=/path/to/external/scripts
```

## 贡献
https://gitee.com/bane-dysta/banetask2

## 更新日志

### v2.0.1
- script支持
- 自动计算工作流融合

### v2.0.0
- 全新的 .bt 文件格式
- 支持 ORCA 程序
- 改进的模板系统
- 增强的项目管理功能
- 更好的错误处理和日志系统

---

**作者**: Bane Dysta  
**版本**: 2.0.1

