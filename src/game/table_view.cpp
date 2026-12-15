#include "game/session.h"
#include "game/cards.h"

#include <algorithm>
#include <cstdlib>
#include <iomanip>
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

void show_ranking(std::ostream& out, const Message& msg, bool color) {
    struct Entry { int seat; long long score; };
    std::vector<Entry> rows;
    long long peak = 1;
    const int count = msg.get_int("count");
    for (int i = 0; i < count; ++i) {
        const auto key = "score" + std::to_string(i);
        if (!msg.has(key)) return;
        const long long score = msg.get_int(key);
        rows.push_back({i, score});
        peak = std::max(peak, std::abs(score));
    }
    std::ranges::stable_sort(rows, std::greater{}, &Entry::score);

    const int rounds = msg.get_int("rounds");
    const int self = msg.get_int("self");
    out << "\n── UNO 积分榜 ──  已结算 " << rounds << " 局\n"
        << " 名次    总分   -         0         +   玩家\n";
    const char* medals[] = {"\033[38;2;17;24;39;48;2;250;204;21m",
                            "\033[38;2;17;24;39;48;2;203;213;225m",
                            "\033[38;2;17;24;39;48;2;253;164;94m"};
    constexpr int width = 10;
    const std::string space(width, ' ');
    int place = 0;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const auto [seat, score] = rows[i];
        if (i == 0 || score != rows[i - 1].score) place = static_cast<int>(i) + 1;
        const bool medal = color && rounds > 0 && place <= 3;
        out << " " << (medal ? medals[place - 1] : "") << " " << std::setw(2)
            << place << " " << (medal ? "\033[0m" : "")
            << std::setw(8) << ((score > 0 ? "+" : "") + std::to_string(score)) << "   ";

        const int length = (std::abs(score) * width + peak - 1) / peak;
        std::string bar;
        if (color && score) bar = score > 0 ? "\033[38;2;34;197;94m" : "\033[38;2;248;95;95m";
        for (int j = 0; j < length; ++j) bar += "█";
        if (color && score) bar += "\033[0m";
        const std::string padding(width - length, ' ');
        out << (score < 0 ? padding + bar : space) << "│" << (score > 0 ? bar + padding : space)
            << "   #" << seat << " " << msg.get("name" + std::to_string(seat))
            << (seat == self ? "（你）" : "") << "\n";
    }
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
    if (type == "RANKING") {
        show_ranking(out(), msg, pretty() && use_color(out()));
    } else if (!pretty()) {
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
