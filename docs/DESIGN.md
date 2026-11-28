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
