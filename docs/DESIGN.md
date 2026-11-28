# Design and debugging record

## Class responsibilities

## Strategy choice

## Namespace boundaries

## State transitions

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
