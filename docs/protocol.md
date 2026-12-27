# 双向协议与状态核对

管理端监听 `127.0.0.1:42633`。三台柜机分别持有 QTcpSocket，每行一帧 UTF-8 紧凑 JSON，以 LF 结束。每个 Wire 保存自己的未完成帧，单帧上限 65536 字节。同一连接的对端会话和设备编号固定，序号必须递增。注册前仅接受 hello，相同编号不重复注册。

| 字段 | 含义 |
|---|---|
| deviceId | 0、1、2 对应东门、北区、图书馆 |
| sessionId / seq | 每次新建连接时生成的发送端会话号，及从 1 开始的递增整数 |
| timestamp | UTC ISO 8601，毫秒精度 |
| requestId | 一次操作的请求编号，非业务消息可为空字符串 |
| type / payload | 消息类型及其对象载荷 |

| 方向 | 类型与用途 |
|---|---|
| 柜 → 管 → 柜 | hello 注册，welcome 接收，sync 下发数据库实例标识和初始占用位图。已存在同实例快照时柜端优先使用本地状态 |
| 柜 → 管 → 柜 | snapshot 上报 24 位 items、active、mode、jam、lastReq、timed、instance。管理端核对后回 ready。active 为 -1 时门全部关闭，否则取 0–23 |
| 柜 → 管 → 柜 | heartbeat 每 3 秒发送，pong 回复。超过 9 秒无有效消息，管理端断开。模拟器每 1.5 秒尝试恢复 |
| 柜 → 管 | deposit 携带 tracking 与 size（0 小、1 中、2 大），pickup 携带字符串 code。管理端远程检查直接进入 Controller::remote |
| 管 → 柜 → 管 | open 包含 box 和 mode。柜端回复 ack，再报告实际门磁。3 秒未收到匹配快照则发送 snapshotRequest，不重复开门 |
| 管 → 柜 | result 携带 text 和可选 code。取件码仅供演示，在管理端日志和导出中用星号替代 |

## 存储与恢复

SQLite 的 parcel 表以 tracking 为主键，部分唯一索引约束活动格口与取件码。pending 每柜一笔，requests 保存已使用的业务编号。audit、alarm 分别记录操作和异常，确认不等于恢复。meta 存放数据库实例标识。柜端通过 QSaveFile 写入三个独立快照。控制器仅允许未决格口在对应请求期间出现账实变化，其他不一致暂停控制并提示核对。

- 关门有件且正在投件时生成订单。空格关门取消预留。
- 关门无件且原有订单时结单。关门仍有件则保留原码。门未关期间不得分配。掉线后不立即清除 pending，重连核对实际快照再决定结单或取消。
- 控制器通过枚举意义的操作类型、门状态、包裹状态和挂起记录实现显式状态转换，见 `manager/reconcile.cpp`。没有依赖外部状态机库。
- 预置数据规则见 `manager/store.cpp`。`DEMO-H` 是前六天虚构的已取记录。初始化只在新数据库执行。真实业务量由当前模拟操作产生。自动化用例见 `tests/tests.cpp`。
