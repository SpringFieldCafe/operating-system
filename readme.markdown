# 操作系统课程实验

| 目录 | 实验 | 语言与工具 | 实验内容 |
| --- | --- | --- | --- |
| [`exp1/`](exp1/) | 时钟中断 | C++17、Qt 6 | 用 Linux `timerfd` 驱动小车沿对角线行驶，支持四档调速和后台运行。 |
| [`exp2/`](exp2/) | 进程同步 | Python、ManimGL | 用信号量协调四个进程在双槽果盘中取放水果，演示互斥、等待和唤醒。 |
| [`exp4/`](exp4/) | 进程调度 | Python、JupyterLab | 按动态优先数调度五个进程，逐步展示就绪队列和剩余运行时间的变化。 |

各实验的源码或 Notebook 放在对应的 `src/` 目录下。实验 2 和 4 的题目见各自的 `doc/` 目录。

[`reports/`](reports/) 存放实验报告和配图，[`exam-review/`](exam-review/) 收录银行家算法例题和练习。

## 快速运行

每个实验都从仓库根目录开始。

**[实验 1 · 时钟中断](exp1/README.md)**

在支持图形界面的 Ubuntu 中[安装依赖](exp1/README.md#新环境依赖)后运行 `bash exp1/run.sh`。使用 WSL 2 和 WSLg 时，也可在 Windows 双击 `exp1/启动实验1.cmd`。

**[实验 2 · 进程同步](exp2/README.md)**

准备好 Git 和 Python，首次运行时安装依赖并下载表情素材。窗口打开后，在同一终端输入 `demo()` 播放动画。

```sh
python -m pip install -r exp2/requirements.txt
cd exp2/src
python pi_family/expression_assets.py
python -m fruit_lab
```

**[实验 4 · 进程调度](exp4/README.md)**

使用 Python 3.10 或更高版本启动 JupyterLab，打开 [`exp4/src/`](exp4/src/) 下的任一 Notebook，运行全部单元格。

```sh
python -m pip install -r exp4/requirements.txt
python -m jupyterlab
```
