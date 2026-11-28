# AIM 2627 C++ OOP Coursework 02

仓库拣货机器人任务分配系统。全部任务规格见 [Problem.pdf](Problem.pdf)，本 README 只负责本地启动。

```bash
cmake -S . -B build
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
./build/debug_task
```

## 修改范围

- 可以修改：`include/`、`src/`、`README.md`、`docs/`。
- 不要修改：`tests/`、`tools/`、`.github/`、`CMakeLists.txt`、`Problem.pdf`。
- `src/debug/main.cpp` 是 Q4 的独立调试任务；不要通过绕开缺陷的输出方式得分。

## ROS 2 演示

ROS 2 部分在 `ros2_ws/` 中独立构建，复用 `include/` 和 `src/` 的核心实现。课程使用 ROS 2 Jazzy，演示不依赖硬件。命令见题面 Q2。

## 文档交付

在 `docs/README.md` 和 `docs/DESIGN.md` 中完成 Q5。初始文件只是提示骨架，正式要求以题面为准。
## Agent 会话归档

允许并鼓励合理使用 AI 辅助开发，但必须保留可核对的过程记录。参照 Python CW 与 C++ Assessment 01，本作业使用 Agent Session Commit（AgentLedger）v0.1.5。

在个人学生仓库根目录配置，不要在教师完整目录或其他项目中安装：

```bash
python -m venv .venv-agent-session-commit
source .venv-agent-session-commit/bin/activate
python -m pip install --index-url https://pypi.org/simple 'agent-session-commit[pre-commit]==0.1.5'
agent-session-commit install --pre-commit
agent-session-commit status
```

每次正常 `git commit` 后，post-commit hook 会把新增 AI 会话打包到 `.agent-sessions/bundles/` 并 amend 到同一提交。`.agent-sessions/bundles/` 必须提交；`.agent-sessions/source/` 与 `.venv-agent-session-commit/` 已忽略。没有使用 AI 时，在 README 末尾明确声明并提供开发记录。

提交前检查：

```bash
git rev-parse HEAD
git show --stat HEAD -- .agent-sessions/
```

## AI 使用与开发过程

本作业使用了 OpenAI Codex。因为是期中周，周五才考完试，所以的确ai占了大头，每一步先由我确定修改范围，再由 Codex 协助阅读题面、编写和检查 C++ 代码、运行测试及整理文档。Git 提交由我在 GitHub Desktop 操作。

Q1 和 Q3 通过公开测试与结构检查验证。Q4 先运行原程序记录错误输出，再用相同事件复测，并额外核对六组边界输入。Q2 在 Ubuntu 24.04.5 LTS 与 ROS 2 Jazzy 中联调，用两个独立订阅器记录六组消息，并检查两节点退出。具体命令和结果文档。

课程指定的归档位置为 `.agent-sessions/bundles/`。截至 2026-11-28 整理文档时，个人仓库已有 Agent Session Commit 0.1.5 和 post-commit 钩子，该目录中尚无可核对的会话包。本次 Codex 聊天从作业仓库之外的 `AIM cpp` 目录启动。0.1.5 的 Codex 采集器按会话启动目录匹配仓库，因此本次会话存在归档缺口。
因此让ai导出了聊天记录

供审阅的[作业开发对话节选](docs/AI-TRANSCRIPT.md)按时间收录了 Q1 至 Q5 的需求、实现、调试和测试讨论。这是从可见消息导出的补充记录，AgentLedger 自动归档情况见上段。另外使用对话式ai帮助生成关键提示词
