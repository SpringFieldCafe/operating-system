# 实验 1 · 海岸公路

在 Ubuntu 里运行 C++ 与 Qt 6 小车。WSLg 显示一个带 Linux 任务栏的窗口。

## 启动

本机双击 `启动实验1.cmd`，或在 Ubuntu 的 `exp1` 目录运行 `bash run.sh`。第一次启动会用 qmake6 和 make 编译，后续按源码、Qt 和编译器版本复用构建。

| 操作 | 结果 |
|---|---|
| 点击 0.5×、1×、1.5×、2×，或按数字 1 到 4 | 切换到 36、72、108、144 km/h |
| 点击「数据」或按 D | 展开用时、后台时长和圈数 |
| 点击「数据」右边的 × | 隐藏小车，继续行驶 |
| 右键 Linux 右下角的海浪图标 | 选择「恢复」或「退出」 |
| Ctrl+Q | 直接退出 |

外层标题栏的 × 会关闭整个 Linux 显示窗口。演示后台运行请点白色工具栏中的 ×。

## 运行原理

`timerfd` 每 16,666,667 纳秒到期一次，`QSocketNotifier` 通知 Qt 读取累计到期次数。程序按单调时钟计算路程。换档先结算旧速度段。窗口隐藏时继续计时和记录，停止绘制。

每圈模拟 200 米。设圈内进度为 p，车身中心在画布中的坐标为 (62 + 996p, 46 + 428p)。镜头沿道路轻微平移。树冠、屋顶和灯塔分层投影，前景相对地面移动得更快。

## 新环境依赖

使用带图形支持的 WSL 2 Ubuntu，在发行版中执行以下命令。

```bash
sudo apt-get update
sudo apt-get install --no-install-recommends g++ make file qt6-base-dev xserver-xephyr openbox tint2 xauth x11-utils util-linux python3 libxtst6 fonts-noto-cjk
```

程序也可读取已挂载的 Windows 微软雅黑字体。Xephyr、Openbox、tint2 分别提供独立显示、窗口管理和系统托盘。

## 验证

在 Ubuntu 的 `exp1` 目录执行 `bash run.sh --verify`，或在 Windows 终端执行 `.\启动实验1.cmd --verify`。验证脚本在独立显示窗口中点击按钮和托盘菜单，测试四档速度、约 220 毫秒的延迟读取、跨圈、后台运动、恢复和退出。

每次运行新建 `report/runs/` 子目录。查看 `drive.csv` 的事件、纳秒时间、纳米路程、位置、定时次数、回调和重绘计数。验证模式额外保存截图和 `checks.json`。终端原始记录与时间文件可用 `scriptreplay -t 12-build.time 12-build.tty` 回放。
