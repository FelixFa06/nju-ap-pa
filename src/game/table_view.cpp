#include "game/session.h"
#include "game/cards.h"

#include <cstdlib>
#include <unistd.h>

namespace uno {
namespace {

bool use_color(std::ostream& out) {
    return &out == &std::cout && ::isatty(STDOUT_FILENO) && !std::getenv("NO_COLOR");
}

std::string card_badge(const std::string& code, bool color) {
    const std::string label = "[" + code + "]";
    if (!color) return label;
    // 38;2 sets the foreground RGB, 48;2 sets the background RGB.
    const char* style = "\033[38;2;255;255;255;48;2;126;34;206m";
    switch (parse_card(code).color) {
    case 'R': style = "\033[38;2;255;255;255;48;2;185;28;28m"; break;
    case 'Y': style = "\033[38;2;17;24;39;48;2;250;204;21m"; break;
    case 'G': style = "\033[38;2;17;24;39;48;2;74;222;128m"; break;
    case 'B': style = "\033[38;2;255;255;255;48;2;29;78;216m"; break;
    }
    return style + label + "\033[0m";
}

std::string action_text(const Message& table, bool mine) {
    const auto action = table.get("action");
    if (action == "challenge") return mine ? "请决定是否质疑 +4 · challenge yes / challenge no" : "正在决定是否质疑 +4";
    if (action == "swap") return mine ? "swap <座位号> 换牌 · swap " + table.get("self") + " 不换" : "正在决定是否换牌";
    if (action == "penalty") return "累计罚抽 " + table.get("pending") + " 张" +
                                    (mine ? " · play 叠加 / draw 接受" : "，等待叠加或接受");
    if (action == "drawn") return mine ? "已摸牌 · play 刚摸到的牌 / pass" : "已摸牌，正在决定是否出牌";
    return mine ? "轮到你 · play <牌> / draw" : "正在出牌";
}

} // namespace

void Session::show_pretty_hand() const {
    out() << "手牌   ";
    const bool color = use_color(out());
    const auto& hand = own_hand();
    const std::string* drawn = nullptr;
    if (!m_highlighted_card.empty()) {
        for (const auto& card : hand)
            if (card == m_highlighted_card) drawn = &card;
    }
    for (const auto& card : hand)
        if (&card != drawn) out() << " " << card_badge(card, color);
    if (drawn) {
        out() << (color ? "  │ \033[1m新摸 →\033[0m " : "  │ 新摸 → ")
              << card_badge(*drawn, color);
    }
    out() << "\n" << std::flush;
}

void Session::show_event(const Message& msg) {
    const auto& type = msg.type;
    if (!pretty()) {
        out() << msg.serialize() << "\n";
    } else if (type == "TABLE") {
        const int self = msg.get_int("self");
        const int actor = msg.get_int("player");
        if (self != actor || msg.get("action") != "drawn")
            m_highlighted_card.clear();
        else if (m_highlighted_card.empty() && !own_hand().empty())
            m_highlighted_card = own_hand().back();
        out() << "\n── UNO 牌桌 ──  " << (msg.get_int("direction") == 1 ? "顺时针 →" : "逆时针 ←") << "\n";
        for (int i = 0; i < msg.get_int("count"); ++i) {
            const auto key = std::to_string(i);
            out() << (i == actor ? "▶ " : "  ") << "#" << i << " " << msg.get("name" + key);
            if (i == self) out() << "（你）";
            out() << " · " << msg.get("size" + key) << " 张  ";
        }
        out() << "\n桌面    " << card_badge(msg.get("top"), use_color(out()));
        if (!msg.get("color").empty()) out() << "    有效颜色 " << msg.get("color");
        out() << "\n行动    " << msg.get("name" + std::to_string(actor)) << " · "
              << action_text(msg, self == actor) << "\n";
        show_pretty_hand();
    } else if (type == "PLAYERS") {
        out() << "大厅   ";
        for (int i = 0; i < msg.get_int("count"); ++i)
            out() << " #" << i << " " << msg.get(std::to_string(i));
        out() << "\n";
    } else if (type == "PLAYED") {
        out() << "#" << msg.get("player") << " 打出 " << msg.get("cards") << "\n";
    } else if (type == "DRAWN") {
        out() << "#" << msg.get("player") << " 摸了 " << msg.get("count") << " 张\n";
    } else if (type == "CHALLENGE" && msg.has("result")) {
        const auto result = msg.get("result");
        if (result == "illegal") out() << "质疑成立 · 出 +4 的玩家罚抽 4 张\n";
        else if (result == "draw6") out() << "质疑失败 · 质疑者罚抽 6 张\n";
        else out() << "接受 +4 · 下家罚抽 4 张\n";
    } else if (type == "SWAP" && msg.has("all")) {
        out() << "所有玩家沿出牌方向传递手牌\n";
    } else if (type == "SWAP" && msg.has("with")) {
        out() << "#" << msg.get("player");
        if (msg.get("player") == msg.get("with")) out() << " 选择不换牌\n";
        else out() << " 与 #" << msg.get("with") << " 交换了手牌\n";
    } else if (type == "UNO" || type == "UNOPENALTY") {
        out() << "#" << msg.get("player") << (type == "UNO" ? " 喊出 UNO！" : " 因喊牌规则罚抽 2 张") << "\n";
    } else if (type == "GAMEOVER") {
        out() << "本局结束 · #" << msg.get("winner") << " 获胜，得到 " << msg.get("points") << " 分\n";
    } else if (type == "ABORTED") {
        out() << "对局中止，返回大厅\n";
    } else if (type == "ERROR" || type == "WELCOME") {
        out() << msg.serialize() << "\n";
    }
    out().flush();
}

} // namespace uno
