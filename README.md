# UNO 终端卡牌游戏

本仓库为 2026 年秋季《高级程序设计》的课程大作业: 终端下运行的 UNO 卡牌游戏。

## 编译

```bash
cmake -S . -B build
cmake --build build -j
```

## 运行

```bash
# 终端 1：主机开房间
./build/uno --room=demo --name=Host --seed=42

# 终端 2、终端 3：玩家加入
./build/uno --join --room=demo --name=Alice
./build/uno --join --room=demo --name=Bob
```

在主机终端输入 `start` 开局；`help` 列出当前阶段能敲的命令，`exit` 退出。
`./build/uno --help` 列出全部命令行选项。

## 测试与评分

```bash
./run-tests.sh        # 全部
./run-tests.sh 1      # 阶段一：会话与大厅
./run-tests.sh 2      # 阶段二：基础规则
./run-tests.sh 3      # 阶段三：拓展规则
```

提交方式、验收安排与评分构成见 `docs/manual.pdf`。

## 文档

| 文件 | 内容 |
|---|---|
| `docs/manual.pdf` | 实验指导手册：三个阶段的任务、注意事项、运行与测试 |
| `docs/rules.pdf` | UNO 规则、拓展规则、确定性洗牌契约 |
| `docs/protocol.pdf` | 通信协议字段表与可观察语义 |


## 创意拓展：彩色终端牌桌

在想使用可视化牌桌的终端加上 `--pretty`。显示当前出牌方向、玩家座位顺序，座位前的 ▶ 标记当前行动者。每位玩家看到自己的彩色牌面。

示例测试命令：

```bash
# 终端 1
./build/uno --pretty --room=table --name=Host --deck=W4,R1,G3,Y4,B2,G5,Y6,B7,R2,Y3,G4,B5,R6,G8,R5,Y1,Y2,Y5,Y8
# 终端 2
./build/uno --pretty --join --room=table --name=Alice
```

### 房间积分榜

在大厅或对局中输入 `rank`，仅自己可见。榜单按累计净分从高到低排列，同分并列。
加上 `--pretty` 可看到前三名的金银铜标记，以及以零为界的红绿分数条。

每局正常结束时，赢家获得其他玩家的剩余手牌总分，其他玩家各自扣除手牌分。中止的对局不计分。
积分随当前房间内的玩家保留，改名不影响积分，离房后重新加入从零开始。
