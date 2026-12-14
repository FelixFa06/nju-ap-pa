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


## 彩色终端牌桌

在想使用牌桌的终端加上 `--pretty`。座位前的 ▶ 标记当前行动者，每位玩家只看到自己的牌面。牌桌按行动追加，终端中可以向上翻看历史。重定向输出或设置 `NO_COLOR=1` 时显示纯文本。

用两个终端试一局固定的 +4 质疑和 7 换牌：

```bash
# 终端 1
./build/uno --pretty --room=table --name=Host --deck=W4,R1,G3,Y4,B2,G5,Y6,B7,R2,Y3,G4,B5,R6,G8,R5,Y1,Y2,Y5,Y8
# 终端 2
./build/uno --pretty --join --room=table --name=Alice
```

1. Host 输入 `start`，再输入 `play W4 blue`。两边会显示等待 Alice 决定，Alice 可以看到质疑命令。
2. Alice 输入 `challenge yes`。Host 出牌时还有红色的 R1，质疑成立，Host 从 6 张变为 10 张。Alice 获得回合，有效颜色为蓝色。
3. Alice 输入 `play B7`，再输入 `swap 0`。交换后 Host 有 6 张，Alice 有 10 张，可用 `cards` 查看自己的新手牌。
