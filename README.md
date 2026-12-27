# 智能快递柜状态监控与管理系统

Qt 课程设计第 33 题。管理端通过本机 TCP 对接独立的柜机模拟器，管理东门驿站、北区宿舍、图书馆三处各 24 格的虚拟快递柜。全程使用虚构数据，无硬件、云平台或短信依赖。

## 在 Qt Creator 中打开

1. 打开根目录 `SmartLocker.pro`，选 Desktop Qt 5.12.11 MinGW 64-bit 套件。本项目在 Windows、Qt Creator 4.15.0 配套的 Qt 5.12.11、MinGW 7.3.0 64 位工具链测试，使用 C++14、qmake，依赖 Widgets、Network、SQL、SQLite 驱动，测试工程还需要 Qt Test。
2. 选择 Release，构建全部子工程。可执行文件在影子构建目录的 `bin`。首次构建若只运行管理端子工程，模拟器可能尚未生成。
3. 选择 `LockerManager` 运行。管理员账号 `admin`，演示密码 `admin123`。登录自动启动 `LockerSimulator`，快递员账号 `courier`，演示密码 `courier123`。两个窗口分别关闭。管理端传入 `--manager-only` 可禁用自动启动。
4. 这些账号只展示角色交互。系统仅在本机回环地址运行，账号为演示常量，协议未加密，禁止接入真实柜锁或存入真实个人信息。

## 命令行构建与验证

在 Qt MinGW 命令环境、项目根目录执行下列 PowerShell 命令。

```powershell
New-Item -ItemType Directory -Force build
Set-Location build
qmake ..\SmartLocker.pro CONFIG+=release CONFIG-=debug
mingw32-make -j4
.\bin\LockerTests.exe -o results.txt,txt
.\bin\LockerManager.exe
```

测试使用临时数据库和本机 49632 端口，需留约 40 秒，期间会自动操作独立的测试窗口。可设置 `LOCKER_SHOTS` 为绝对目录，生成截图和脱敏 `protocol.jsonl`。测试包含实际 15 秒超时、暂停心跳、跨柜错码、重放、满柜、断线续办、重启和窗口投取件。

## 演示与数据

- 首次启动使用 21 笔在柜订单及 90 笔 `DEMO-H` 开头的已取演示历史。东门 A03 初始码 `582314`，A01 为滞留订单。初始在柜码为 582312 加上站点序号乘 100 和零起始格口序号。投件后使用模拟通知显示的随机 6 位码。
- 投件在柜机端输入新单号和尺寸，验证快递员，再点放入包裹和关闭柜门。取件验证后先取出再关门。一次只允许同一柜机有一笔进行中的操作，其他柜机独立运行。管理员远程开门后也在模拟器操作格口。
- 调试页可模拟卡门、丢命令、非法报文、掉线和心跳丢失。丢命令 3 秒后核对快照，开门 15 秒后尝试自动关闭。包裹满 24 小时提醒，仍可取件。
- 默认数据目录为 `%LOCALAPPDATA%\SmartLockerCourse`，含 `locker.db` 和每台柜机的 JSON 快照。勿单独改动两端数据。要重新演示，关闭两程序后将环境变量 `LOCKER_DATA_DIR` 设为新的空目录，保留原有数据。`LOCKER_PORT` 可覆盖默认端口 42633，两程序配置必须一致。
- 发布时把两个 EXE 复制到同一空目录，执行 `windeployqt --release --no-translations LockerManager.exe LockerSimulator.exe`，确认 `platforms/qwindows.dll` 和 `sqldrivers/qsqlite.dll` 存在。运行时保留整个目录。

详见 [协议与模拟数据说明](docs/protocol.md)、[项目设计和验收计划](docs/design.md)、[演示与答辩](docs/demo.md)。设计稿为方案阶段留档，实际表名和实现以源码与协议说明为准。
