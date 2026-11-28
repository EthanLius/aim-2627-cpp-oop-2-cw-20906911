# Operation and verification

## Build

## Debug output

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
