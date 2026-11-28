# Operation and verification

## Build

在仓库根目录打开 Bash，准备 C++17 编译器、CMake 3.16 或更高版本和 Python 3。以下命令已在 Ubuntu 24.04.5 LTS、G++ 13.3.0 下从空构建目录运行。

```bash
cmake -S . -B build
cmake --build build --parallel 4
./build/public_tests
./build/core_demo
python3 tools/validate_structure.py
```

| 检查项 | 实测标准输出 | 退出码 |
| --- | --- | --- |
| 公开测试 | `PUBLIC 2/2` | `0` |
| 核心库演示 | `AIM OOP CW2 1.0` | `0` |
| 工程结构检查 | `Structure OK` | `0` |

## Debug output

在仓库根目录完成上节构建后，运行独立的 Q4 旧控制器。测试事件已写在 `main()` 中，无需输入订单。

```bash
./build/debug_task
```

| 版本 | 同一组订单的实测输出 |
| --- | --- |
| 修复前 | `S1 no -1 yes 0` |
| 修复后（当前版本） | `S1 no 5 yes 0` |

第二个字段 `no` 表示 O2 被拒绝，第三个字段是 S2 的剩余库存。S2 只有 5 件，收到数量为 6 的 O2 时应保留这 5 件。[复现步骤、扣减顺序与边界验证](DESIGN.md#debugging-evidence)

## ROS 2 demo

### Q2 联调记录（2026-11-28）

实测环境为 Ubuntu 24.04.5 LTS 和 ROS 2 Jazzy。将本次作业的 `include/`、`src/` 和 `ros2_ws/src/` 放入干净的临时目录，保留仓库相对路径。从该目录（复现时可从仓库根目录）打开 Bash：

```bash
source /opt/ros/jazzy/setup.bash
cd ros2_ws
colcon build --symlink-install
source install/setup.bash
export ROS_DOMAIN_ID=87
export ROS_AUTOMATIC_DISCOVERY_RANGE=LOCALHOST
```

构建输出为 `Summary: 1 package finished [24.6s]`。启动演示前，另开两个 Bash 终端。两个终端都先执行以下环境设置，再分别订阅一个话题：

```bash
source /opt/ros/jazzy/setup.bash
export ROS_DOMAIN_ID=87
export ROS_AUTOMATIC_DISCOVERY_RANGE=LOCALHOST
```

```bash
# 终端 2
ros2 topic echo /warehouse_events std_msgs/msg/String --field data
```

```bash
# 终端 3
ros2 topic echo /dispatch_results std_msgs/msg/String --field data
```

回到构建终端，先确认两个话题都显示 `Subscription count: 1`，再运行演示并读取退出码：

```bash
ros2 topic info /warehouse_events
ros2 topic info /dispatch_results
timeout --kill-after=5s --signal=INT 30s ros2 launch warehouse_dispatch warehouse_demo.launch.py
echo $?
```

两个订阅器各收到六条消息，按接收顺序列在下表。调度节点终端打印的六条结果也与右列逐行一致。

| 序号 | `/warehouse_events` 实收 | `/dispatch_results` 实收 |
| --- | --- | --- |
| 1 | `ORDER O1 SKU-A 1` | `ACCEPT O1 S1` |
| 2 | `ORDER O2 SKU-A 1` | `ACCEPT O2 S2` |
| 3 | `ORDER O3 SKU-A 2` | `REJECT O3` |
| 4 | `COMPLETE O1` | `COMPLETE O1` |
| 5 | `ORDER O4 SKU-A 3` | `REJECT O4` |
| 6 | `WAIT 1` | `WAITED 1` |

最后一条结果发出后，launch 自行结束，退出码为 `0`。本次日志末尾为：

```text
[INFO] [dispatcher-1]: process has finished cleanly [pid 10222]
[INFO] [simulator-2]: process has finished cleanly [pid 10223]
```

退出后已核对 `/proc/10222` 和 `/proc/10223` 均不存在。复现时用当次日志中的 PID 核对；两个仅用于观察的 `ros2 topic echo` 可在记录完成后按 Ctrl+C 关闭。

## Failure notes

| 现象 | 排查和恢复 |
| --- | --- |
| 在仓库根目录执行 `./build/public_tests` 时提示文件不存在 | 先运行 `pwd` 和 `ls CMakeLists.txt tests/public_tests.cpp` 确认位置，再执行 `cmake -S . -B build` 和 `cmake --build build --target public_tests`。重新运行 `./build/public_tests`，应看到 `PUBLIC 2/2`。 |
| 新终端提示 `ros2: command not found` | 在安装了 Jazzy 的 Ubuntu 终端执行 `source /opt/ros/jazzy/setup.bash`，再执行 `command -v ros2` 和 `echo "$ROS_DISTRO"`。应分别得到可执行文件路径和 `jazzy`。 |
| `ros2 launch` 提示找不到 `warehouse_dispatch` 包 | 在已加载 Jazzy 的终端进入仓库的 `ros2_ws/`，执行 `colcon build --symlink-install`，构建成功后执行 `source install/setup.bash`。用 `ros2 pkg prefix warehouse_dispatch` 确认路径指向本工作区，再运行上节 launch 命令。 |
