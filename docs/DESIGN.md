# Design and debugging record

## Class responsibilities

| 命名空间 | 核心类型或接口 | 职责 |
| --- | --- | --- |
| `warehouse` | `Order`、`PickStation`、`Inventory` | 订单携带 ID、SKU 和数量。每个站点保存库存、机器人状态和当前订单号。`Inventory` 管理站点，筛选空闲且有足够库存的候选，并在预留或释放前校验条件。 |
| `dispatch` | `DispatchPolicy`、`Scheduler`、`DispatchDecision` | 策略从合格候选中选一个站点。`Scheduler` 协调筛选、选站、预留和完成，只在操作成功后追加审计事件。批量提交按输入顺序逐单执行。 |
| `audit` | `Trace`、`TraceEvent` | 按追加顺序保存事件文本，读取时返回副本。`Scheduler` 决定何时记录成功事件。 |
| `app` | `normalize_sku()`、`valid_station_id()`、`valid_order_id()` 和命令行入口 | SKU 去除首尾空白并转为大写。两种 ID 均要求非空且首尾没有空白。库存和机器人状态由 `Inventory` 维护。 |

## Strategy choice

`Inventory::available_for()` 按站点 ID 的字典序返回合格候选。`make_policy()` 按名称创建策略，`Scheduler` 统一调用其 `select()` 接口。两种策略遇到空列表都返回 `std::nullopt`。

下面两行各自从相同的初始状态开始：S1、S2 均空闲，库存分别为 2 和 5，同一订单 `O1 SKU-A 2` 可以完整交给任一站。

| 策略 | 选择 | 原因 |
| --- | --- | --- |
| `priority` | S1 | 取有序候选列表的第一项。 |
| `stock` | S2 | 5 件多于 2 件。若两站库存都为 5，则按 ID 字典序选 S1。 |

## Namespace boundaries

公共声明位于 `include/`，核心实现位于 `src/` 的同名子目录。依赖方向为 `dispatch → warehouse` 和 `dispatch → audit`。`warehouse` 与 `audit` 只依赖标准库，因此核心调度可以单独构建和测试。`Scheduler::inventory() const` 和 `trace() const` 返回只读引用，调用者可以查看最新状态。

本地的 `core_demo` 和 `public_tests` 链接 `aim_oop_core`。ROS 2 包用同一组源文件构建 `warehouse_core`：模拟节点发布事件，调度节点把事件转换成对 `Scheduler` 的调用，再发布结果。旧控制器 `debug_task` 是 Q4 的独立可执行程序。

## State transitions

下表以目标站 S、订单 O、正整数需求量 q 表示一次操作。成功派单只修改选中的站点。成功完成要求 S 正忙且当前订单号与 O 完全相同。

| 操作及结果 | 库存 | 机器人 | 当前订单号 | 审计轨迹 |
| --- | --- | --- | --- | --- |
| 向 S 派单成功 | 减少 q，允许刚好减至 0 | `idle → busy` | 写入 O | 追加 `DISPATCH O S` |
| 完成 S 的 O 成功 | 保留已扣减后的值 | `busy → idle` | 清空 | 追加 `COMPLETE O S` |
| 派单失败，例如无合格站 | 所有站点保持原值 | 保持原状态 | 保留原值 | 无新增 |
| 重复完成、站点不存在或订单号不匹配 | 所有站点保持原值 | 保持原状态 | 保留原值 | 无新增 |

## Debugging evidence

### Q4 修复前复现

在仓库根目录打开 PowerShell，使用 MinGW 的 g++ 编译并运行原始调试程序。以下命令使用 `build` 作为构建目录，可换成其他空目录。

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER=g++
cmake --build build --target debug_task
.\build\debug_task.exe
```

事件已写在 `src/debug/main.cpp` 的 `main()` 中，运行时无需手动输入。初始库存为 S1 = 3、S2 = 5，两台机器人均空闲。程序依次提交 O1（2 件）、提交 O2（6 件）、完成 O1，再提交 O3（1 件）。

修复前实测标准输出如下，进程退出码为 0。

```text
S1 no -1 yes 0
```

O1 占用了 S1。处理 O2 时，S2 只有 5 件，无法满足 6 件的需求。第二个字段 `no` 表示拒单，第三个字段 `-1` 却表明 S2 的库存已被扣减。后续事件只涉及 S1，所以最后打印的 S2 库存仍能反映这次拒单的影响。按题面规则，S2 应保留 5 件。

在 `LegacyDispatcher::submit()` 中，`item.second -= quantity` 先把 S2 库存写成 `5 - 6 = -1`，随后才检查余额并返回拒单。

### Q4 修复结果

`LegacyDispatcher::submit()` 先拒绝数量小于或等于零的订单，再按站点 ID 顺序跳过忙碌站。遇到第一个空闲站时先比较库存与需求量：库存不足就立即返回拒单，库存充足才扣减库存、标记忙碌并登记订单号。

按上节命令从空构建目录重新编译并运行相同事件序列，进程退出码为 0，实测输出为

```text
S1 no 5 yes 0
```

O2 被拒绝后，S2 保留了原有的 5 件库存。完成 O1 后，S1 用剩余的 1 件接下 O3，最终库存为 0。

### Q4 边界验证

用临时 C++17 测试程序直接调用修复后的 `LegacyDispatcher::submit()`，并通过 `stock()`、`busy()` 读取两站状态。初始库存为 S1 = 2、S2 = 5，两站均空闲。下表各行按顺序在同一个调度器上运行。

| 场景 | 输入（订单号，数量） | 预期结果 | 实测结果（派单；S1；S2） |
| --- | --- | --- | --- |
| 数量为零 | Z，0 | 拒单，两站保持初始状态 | 拒单；2 空闲；5 空闲 |
| 数量为负 | N，-1 | 拒单，两站保持初始状态 | 拒单；2 空闲；5 空闲 |
| 首个空闲站库存不足 | A，3 | S1 仅有 2 件，立即拒单，即使 S2 有 5 件 | 拒单；2 空闲；5 空闲 |
| 拒单后库存刚好够 | B，2 | S1 接单并扣至 0，S2 空闲 | S1 接单；0 忙碌；5 空闲 |
| 跳过忙碌站 | C，1 | 跳过 S1，S2 接单并剩 4 件 | S2 接单；0 忙碌；4 忙碌 |
| 两站均忙 | D，1 | 拒单，两站仍忙碌，库存各为 0 和 4 | 拒单；0 忙碌；4 忙碌 |
