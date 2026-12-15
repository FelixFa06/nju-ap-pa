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

## 创意拓展

| 功能 | 使用时机 | 用法 |
|---|---|---|
| 彩色终端牌桌 | 启动程序时 | 在启动命令中加上 `--pretty` |
| 手动整理手牌 | 对局中 | 输入 `sort` |
| 房间积分榜 | 大厅或对局中 | 输入 `rank` |

房主和其他玩家都可以使用这三项功能。每个终端可以独立选择是否开启彩色显示，`sort` 和 `rank` 在普通模式下也可用。

### `--pretty` 彩色终端牌桌

牌桌按座位顺序显示玩家姓名和剩余手牌数，用 `▶` 标记当前行动者，用 `（你）` 标记自己。

每位玩家只能看到自己的手牌牌面。行动栏会提示下一步可以输入的指令。

在两个终端分别运行以下命令，等 Alice 加入后，由 Host 输入 `start`。

```bash
# 终端 1
./build/uno --pretty --room=table --name=Host --deck=W4,R1,G3,Y4,B2,G5,Y6,B7,R2,Y3,G4,B5,R6,G8,R5,Y1,Y2,Y5,Y8
# 终端 2
./build/uno --pretty --join --room=table --name=Alice
```

Host 看到的首局牌桌如下。实际终端中，数字牌和功能牌按牌色显示，万能牌使用紫色。

```text
── UNO 牌桌 ──  顺时针 →
▶ #0 Host（你） · 7 张    #1 Alice · 7 张
桌面    [R5]    有效颜色 red
行动    Host · 轮到你 · play <牌> / draw
手牌    [W4] [R1] [G3] [Y4] [B2] [G5] [Y6]
```

### `sort` 手动整理手牌

输入 `sort` 可将自己的手牌按照颜色和牌面排序整理。

即使还没轮到自己，也可以整理手牌。排序不消耗回合，之后摸牌也不会自动重排。

接着上面的牌局，Host 依次输入 `sort` 和 `draw`，可以看到整理后的手牌和单独标出的新牌。

```text
手牌    [R1] [Y4] [Y6] [G3] [G5] [B2] [W4]  │ 新摸 → [Y1]
```

普通摸牌后，`--pretty` 会将新牌标在手牌右侧，方便判断能否立即打出。

### `rank` 房间积分榜

输入 `rank` 查看当前房间的累计净分，只有查询者能看到榜单。对局中查询时，只统计已经结算的牌局。

排行榜显示示例如下：

```text
── UNO 积分榜 ──  已结算 1 局
 名次    总分   -         0         +   玩家
   1     +198             │██████████   #0 Host
   2      -29           ██│             #2 Bob
   3     -169    █████████│             #1 Alice（你）
```

在 `--pretty` 模式下，排行榜的显示有色彩美化。