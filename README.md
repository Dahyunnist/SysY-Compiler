# SysY Compiler

这是我在浙江大学编译原理课程中用 C++17 实现的 SysY 编译器。它将 SysY 源程序编译为 RISC-V 汇编，也可以输出编译过程中生成的 Accipit 中间代码。

默认分支 `lab4` 包含完整的编译流程。`lab0` 到 `lab3` 保留了各阶段的实现，方便对照阅读。

## 构建

在 Linux 或 WSL 下，构建需要支持 C++17 的 G++、GNU Make、Flex 和 Bison。以 Ubuntu 为例：

```bash
sudo apt install build-essential flex bison git
git clone https://github.com/Dahyunnist/SysY-Compiler.git
cd SysY-Compiler
make
```

构建完成后，仓库根目录下会生成可执行文件 `compiler`。构建和编译示例都不依赖课程测试集。

## 编译一个小程序

将下面的程序保存为 `sum.sy`。它计算从 1 到 10 的整数之和，返回值为 55。

```c
int main() {
    int i = 1;
    int sum = 0;
    while (i <= 10) {
        sum = sum + i;
        i = i + 1;
    }
    return sum;
}
```

```bash
./compiler sum.sy sum.s
./compiler sum.sy sum.ir --qemu --ir
```

第一条命令生成供 Venus 模拟器运行的 RISC-V 汇编。第二条命令输出中间代码。对照两个文件，可以看到 `while` 循环的条件判断和回跳分别对应哪些指令。

省略输出文件名时，编译器会把结果写到终端。默认开启的 `--venus` 与 `--ir` 互斥，因此输出中间代码时需要同时传入 `--qemu`。这一步无需安装 QEMU。

## 源码与实验报告

从 [src/main.cpp](src/main.cpp) 可以看到编译器如何依次调用各个模块。下面的报告记录了每个阶段的设计和实现细节。

| 实验报告 | 主要工作 | 源码 |
| --- | --- | --- |
| [词法与语法分析](reports/lab1.md) | 识别源程序中的符号，构建语法树 | [lexer](src/lexer)、[parser](src/parser)、[ast](src/ast) |
| [语义分析](reports/lab2.md) | 检查变量的作用域、表达式类型和函数参数 | [semantic](src/semantic) |
| [中间代码生成](reports/lab3.md) | 将表达式、分支和循环翻译为 Accipit 中间代码 | [ir](src/ir) |
| [目标代码生成](reports/lab4.md) | 生成 RISC-V 指令，处理寄存器分配和函数调用 | [codegen](src/codegen) |

## 运行课程测试

测试集以 Git 子模块的形式托管在 ZJUGit，需要有权访问 [sp26-tests](https://git.zju.edu.cn/compiler/sp26-tests)。默认的 `lab4` 测试使用 Java 运行 Venus。请先安装 Java，并在 Python 3 环境中执行：

```bash
git submodule update --init sp26-tests
python3 -m pip install -r sp26-tests/requirements.txt
make test
```

`make test` 根据当前分支名选择测试集。超时时间等选项可在 [config.toml](config.toml) 中调整。
