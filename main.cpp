/*
 * ═══════════════════════════════════════════════════════════════════
 *  Pomeau-Manneville Intermittency Routes to Chaos
 *  间歇性混沌之路 · 蝴蝶效应 · 混沌理论
 * ═══════════════════════════════════════════════════════════════════
 *
 *  Concept: Yves Pomeau & Paul Manneville (1980)
 *  三种间歇性混沌通道:
 *    Type-I  : 切分叉 (saddle-node on a limit cycle)
 *    Type-II : Hopf分叉 (frequency locking → chaos)
 *    Type-III: 倍周期分叉 (period-doubling → chaos)
 *
 *  蝴蝶效应: 平静期（层流）→ 突然爆发 → 回归平静
 *           初值决定哪次爆发，敏感依赖性明显
 *
 *  Build: g++ -std=c++17 -O3 -o intermittency main.cpp -lsfml-graphics -lsfml-window -lsfml-system
 */

#include <SFML/Graphics.hpp>
#include <vector>
#include <cmath>
#include <random>
#include <iomanip>
#include <sstream>

using namespace std;

// ── 通用参数 ──────────────────────────────────────────
const int WIDTH  = 1200;
const int HEIGHT = 800;
const double PI  = 3.14159265358979323846;

// ═══════════════════════════════════════════════════════
//  Type-I Intermittency — 切分叉 (saddle-node)
//  Map: x_{n+1} = x_n + r - x_n^3
//  当 r→0 时，在 x≈0 附近出现长层流期夹杂短爆发
// ═══════════════════════════════════════════════════════
struct TypeI {
    double r;       // 控制参数 (r>0 越小区间隔越长)
    double x;       // 状态变量

    TypeI(double _r=0.001, double _x=0.01) : r(_r), x(_x) {}

    // 归一化到[0,1]用于颜色映射
    double normalize(double val, double lo, double hi) const {
        return max(0.0, min(1.0, (val - lo) / (hi - lo)));
    }

    void step() {
        // 精确切分叉映射
        x = x + r - x * x * x;
    }

    // 模拟一次长序列，返回各点
    vector<pair<int,double>> generate(int total_steps, int skip) {
        vector<pair<int,double>> seq;
        for (int n = 0; n < total_steps + skip; ++n) {
            step();
            if (n >= skip) seq.emplace_back(n - skip, x);
        }
        return seq;
    }

    // 检测当前是否为"平静期"（|x| 很小）
    bool isLaminar(double thresh=0.05) const {
        return fabs(x) < thresh;
    }
};

// ═══════════════════════════════════════════════════════
//  Type-III Intermittency — 倍周期分叉 → 混沌
//  Map: x_{n+1} = -r·x_n - x_n^3  (三次映射变体)
//  典型的倍周期路线进入混沌后产生间歇性爆发
// ═══════════════════════════════════════════════════════
struct TypeIII {
    double r;
    double x;

    TypeIII(double _r=2.5, double _x=0.01) : r(_r), x(_x) {}

    void step() {
        // -r·x - x³ 映射 (与Logistic r=4混沌窗口对应)
        x = -r * x - x * x * x;
    }

    vector<pair<int,double>> generate(int total_steps, int skip) {
        vector<pair<int,double>> seq;
        for (int n = 0; n < total_steps + skip; ++n) {
            step();
            if (n >= skip) seq.emplace_back(n - skip, x);
        }
        return seq;
    }

    bool isLaminar(double thresh=0.05) const {
        return fabs(x) < thresh;
    }
};

// ═══════════════════════════════════════════════════════
//  彩色渐变色带 (SFML Color Map)
// ═══════════════════════════════════════════════════════
sf::Color heatColor(double t) {
    // t∈[0,1]  黑→红→黄→白（代表混沌强度）
    t = max(0.0, min(1.0, t));
    if (t < 0.25f) {
        return sf::Color(0, 0, static_cast<sf::Uint8>(t * 4 * 255));
    } else if (t < 0.5f) {
        return sf::Color(0, static_cast<sf::Uint8>((t - 0.25) * 4 * 255), 255);
    } else if (t < 0.75f) {
        return sf::Color(static_cast<sf::Uint8>((t - 0.5) * 4 * 255), 255, 255);
    } else {
        return sf::Color(255, 255, static_cast<sf::Uint8>((1.0 - t) * 4 * 255));
    }
}

sf::Color laminarColor(double t) {
    // 蓝色系：平静期
    return sf::Color(static_cast<sf::Uint8>(30 * t),
                     static_cast<sf::Uint8>(80 * t),
                     static_cast<sf::Uint8>(255));
}

// ═══════════════════════════════════════════════════════
//  绘制时间序列 (上部)
// ═══════════════════════════════════════════════════════
void drawTimeSeries(sf::RenderWindow& win,
                    const vector<pair<int,double>>& seq,
                    double x0, double y0, double w, double h,
                    bool laminar_mode, int mode)
{
    if (seq.empty()) return;
    double max_step = seq.back().first;
    double max_val = 0.0;
    for (auto& p : seq) max_val = max(max_val, fabs(p.second));
    if (max_val < 1e-9) max_val = 1.0;

    sf::VertexArray lines(sf::LineStrip, seq.size());
    for (size_t i = 0; i < seq.size(); ++i) {
        double t_step = seq[i].first / max_step;
        double t_val  = (fabs(seq[i].second) + 1e-9) / max_val;

        double sx = x0 + t_step * w;
        double sy = y0 + h - t_val * h;

        sf::Color col = laminar_mode
            ? laminarColor(t_val)
            : heatColor(t_val);
        lines[i].position = sf::Vector2f(sx, sy);
        lines[i].color    = col;
    }
    win.draw(lines);
}

// ═══════════════════════════════════════════════════════
//  绘制 Bifurcation Diagram (左下)
// ═══════════════════════════════════════════════════════
void drawBifurcationDiagram(sf::RenderWindow& win,
                            double x0, double y0, double w, double h,
                            int mode)
{
    const int R_STEPS = 600;
    const int SKIP    = 500;
    const int KEEP    = 80;
    const double R_MIN = (mode == 1) ? 0.0001 : 1.5;
    const double R_MAX = (mode == 1) ? 0.01   : 3.5;

    sf::VertexArray pts(sf::Points, R_STEPS * KEEP);

    for (int i = 0; i < R_STEPS; ++i) {
        double r = R_MIN + (R_MAX - R_MIN) * i / R_STEPS;
        double x = 0.01;
        for (int s = 0; s < SKIP; ++s) {
            if (mode == 1) {
                x = x + r - x * x * x;        // Type-I
            } else {
                x = -r * x - x * x * x;       // Type-III
            }
        }
        for (int k = 0; k < KEEP; ++k) {
            if (mode == 1) {
                x = x + r - x * x * x;
            } else {
                x = -r * x - x * x * x;
            }
            double px = x0 + (i * w) / R_STEPS;
            double py = y0 + h - (fabs(x) / 0.5) * h;
            py = max(y0, min(y0 + h - 1.0, py));
            sf::Color col = (mode == 1)
                ? sf::Color(80, 200, 255)
                : sf::Color(255, 120, 80);
            pts[i * KEEP + k].position = sf::Vector2f(px, py);
            pts[i * KEEP + k].color    = col;
        }
    }
    win.draw(pts);
}

// ═══════════════════════════════════════════════════════
//  Lyapunov Exponent λ (λ>0 混沌, λ<0 秩序)
// ═══════════════════════════════════════════════════════
double lyapunovTypeI(double r) {
    // λ = ln|1 - 3x*²| 在不动点 x* = ±√r 处的平均值
    // 近似: λ ≈ E[ln|1 - 3r|] for small r → 负 (秩序)
    // 真实计算需要数值积分
    double x_star = sqrt(max(r, 0.0));
    if (r < 1e-7) return -10.0; // 接近分叉点, λ→-∞
    double deriv = fabs(1.0 - 3.0 * x_star * x_star);
    return log(max(deriv, 1e-10));
}

double lyapunovTypeIII(double r) {
    // x_{n+1} = -r·x_n - x_n³
    // 导数: |f'(x)| = | -r - 3x² |
    // 在混沌态 r≈2.5-3.0 附近 λ>0
    // 近似: λ ≈ 0.5·ln(r/2) for r in [2.5, 3.0]
    if (r < 2.0) return -1.0;
    if (r > 3.0) return 0.3;
    return 0.5 * log(max(r / 2.0, 0.01));
}

// ═══════════════════════════════════════════════════════
//  主函数
// ═══════════════════════════════════════════════════════
int main()
{
    sf::RenderWindow win(sf::VideoMode(WIDTH, HEIGHT),
                         "Intermittency Routes to Chaos — Pomeau-Manneville 1980",
                         sf::Style::Close);
    win.setFramerateLimit(30);

    // 字体
    sf::Font font;
    bool font_ok = font.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf");
    if (!font_ok) font.loadFromFile("/usr/share/fonts/TTF/DejaVuSansMono.ttf");

    // ── 布局参数 ─────────────────────────────────────
    const double PAD = 20;
    const double TITLE_H  = 50;
    const double TIME_H   = 220;
    const double LYAP_H   = 120;
    const double BIFU_BOX = 280;
    const double BOT_PAD  = 30;

    // Panels
    double time_y0 = PAD + TITLE_H;
    double lyap_y0 = time_y0 + TIME_H + PAD;
    double bifa_y0 = lyap_y0 + LYAP_H + PAD;
    double bifa_h  = HEIGHT - bifa_y0 - BOT_PAD;

    // Bifurcation diagram 2列
    double bifa_w  = (WIDTH - PAD * 3) / 2;
    double bifa2_x = PAD + bifa_w + PAD;

    // ── 渲染状态 ─────────────────────────────────────
    int mode = 0;          // 0=Type-I, 1=TypeIII
    bool redraw = true;

    // 时间序列数据
    vector<pair<int,double>> seq_cur;
    vector<pair<int,double>> seq_typeIII;
    vector<pair<int,double>> seq_near_critical;

    // 初始序列
    const int TS_STEPS = 2000;

    auto generateSequences = [&](int m) {
        TypeI t1(0.0005, 0.005);
        seq_cur = t1.generate(TS_STEPS, 200);

        TypeIII t3(2.6, 0.001);
        seq_typeIII = t3.generate(TS_STEPS, 200);

        TypeIII t3c(2.5, 0.001);   // 接近混沌阈值
        seq_near_critical = t3c.generate(TS_STEPS, 200);
        redraw = false;
    };

    generateSequences(0);

    // ── 统计计算 ─────────────────────────────────────
    auto stats = [](const vector<pair<int,double>>& seq, double thresh) {
        int lam_cnt = 0, burst_cnt = 0;
        for (auto& p : seq)
            if (fabs(p.second) < thresh) lam_cnt++; else burst_cnt++;
        return pair(lam_cnt, burst_cnt);
    };

    // ── 主循环 ─────────────────────────────────────
    while (win.isOpen()) {
        sf::Event ev;
        while (win.pollEvent(ev)) {
            if (ev.type == sf::Event::Closed)
                win.close();
            if (ev.type == sf::Event::KeyPressed) {
                if (ev.key.code == sf::Keyboard::Space) {
                    mode = (mode + 1) % 2;
                    generateSequences(mode);
                }
                if (ev.key.code == sf::Keyboard::Escape)
                    win.close();
            }
        }

        if (redraw) {
            generateSequences(mode);
        }

        // ── 背景 ────────────────────────────────────
        win.clear(sf::Color(5, 5, 15));

        // ── 标题 ────────────────────────────────────
        sf::Text title;
        title.setFont(font);
        title.setString(
            mode == 0
            ? "Type-I Intermittency  (Saddle-Node)  —  x_{n+1} = x_n + r - x_n^3  [Space] Switch Mode"
            : "Type-III Intermittency (Period-Doubling)  —  x_{n+1} = -r·x_n - x_n^3  [Space] Switch Mode"
        );
        title.setCharacterSize(14);
        title.setFillColor(sf::Color(200, 200, 255));
        title.setPosition(PAD, PAD);
        win.draw(title);

        // 副标题
        sf::Text sub;
        sub.setFont(font);
        sub.setString(
            "Pomeau-Manneville Intermittency (1980)  |  "
            "平静期(层流) + 随机爆发 = 混沌  |  蝴蝶效应: 初值决定爆发时刻"
        );
        sub.setCharacterSize(12);
        sub.setFillColor(sf::Color(120, 120, 180));
        sub.setPosition(PAD, PAD + 28);
        win.draw(sub);

        // ── 时间序列图 (Type-I) ────────────────────
        sf::RectangleShape timeBox(sf::Vector2f(WIDTH - PAD*2, TIME_H));
        timeBox.setPosition(PAD, time_y0);
        timeBox.setFillColor(sf::Color(8, 8, 25));
        timeBox.setOutlineColor(sf::Color(40, 40, 80));
        timeBox.setOutlineThickness(1);
        win.draw(timeBox);

        sf::Text tLabel;
        tLabel.setFont(font);
        tLabel.setString("Type-I: x_{n+1} = x_n + r - x_n^3  (r=0.0005)  — 蓝色=层流期(|x|<0.05)");
        tLabel.setCharacterSize(12);
        tLabel.setFillColor(sf::Color(150, 220, 255));
        tLabel.setPosition(PAD + 5, time_y0 + 5);
        win.draw(tLabel);

        drawTimeSeries(win, seq_cur, PAD + 5, time_y0 + 25,
                        WIDTH - PAD*2 - 10, TIME_H - 30, true, mode);

        // ── Type-III 时间序列 ───────────────────────
        sf::RectangleShape timeBox2(sf::Vector2f(WIDTH - PAD*2, TIME_H));
        timeBox2.setPosition(PAD, time_y0 + TIME_H + PAD);
        timeBox2.setFillColor(sf::Color(15, 8, 8));
        timeBox2.setOutlineColor(sf::Color(80, 40, 40));
        timeBox2.setOutlineThickness(1);
        win.draw(timeBox2);

        sf::Text tLabel2;
        tLabel2.setFont(font);
        tLabel2.setString("Type-III: x_{n+1} = -r·x_n - x_n^3  (r=2.6)  — 暖色=混沌爆发期");
        tLabel2.setCharacterSize(12);
        tLabel2.setFillColor(sf::Color(255, 180, 100));
        tLabel2.setPosition(PAD + 5, time_y0 + TIME_H + PAD + 5);
        win.draw(tLabel2);

        drawTimeSeries(win, seq_typeIII, PAD + 5, time_y0 + TIME_H + PAD + 25,
                        WIDTH - PAD*2 - 10, TIME_H - 30, false, mode);

        // ── Lyapunov Exponent 曲线 ──────────────────
        const int L_STEPS = 400;
        double lyap_h_px = LYAP_H - 30;

        sf::RectangleShape lyapBox(sf::Vector2f(WIDTH - PAD*2, LYAP_H));
        lyapBox.setPosition(PAD, lyap_y0);
        lyapBox.setFillColor(sf::Color(10, 10, 20));
        lyapBox.setOutlineColor(sf::Color(50, 50, 80));
        lyapBox.setOutlineThickness(1);
        win.draw(lyapBox);

        sf::Text lyapLabel;
        lyapLabel.setFont(font);
        lyapLabel.setString("Lyapunov Exponent λ — λ>0 混沌 | λ<0 秩序 | λ→0 临界");
        lyapLabel.setCharacterSize(12);
        lyapLabel.setFillColor(sf::Color(180, 180, 255));
        lyapLabel.setPosition(PAD + 5, lyap_y0 + 5);
        win.draw(lyapLabel);

        // 零线
        double zero_y = lyap_y0 + 15 + lyap_h_px * 0.5;
        sf::VertexArray zeroLine(sf::Lines, 2);
        zeroLine[0].position = sf::Vector2f(PAD, zero_y);
        zeroLine[0].color    = sf::Color(100, 100, 100);
        zeroLine[1].position = sf::Vector2f(WIDTH - PAD, zero_y);
        zeroLine[1].color    = sf::Color(100, 100, 100);
        win.draw(zeroLine);

        // Type-I λ
        const double R_MIN = 0.0001, R_MAX = 0.01;
        sf::VertexArray lamLine(sf::LineStrip, L_STEPS);
        for (int i = 0; i < L_STEPS; ++i) {
            double r = R_MIN + (R_MAX - R_MIN) * i / L_STEPS;
            double l = lyapunovTypeI(r);
            double sx = PAD + (i * (WIDTH - PAD*2)) / L_STEPS;
            double sy = lyap_y0 + 15 + (0.5 - l / 2.0) * lyap_h_px;
            sy = max(lyap_y0 + 15.0, min(lyap_y0 + LYAP_H - 5.0, sy));
            lamLine[i].position = sf::Vector2f(sx, sy);
            lamLine[i].color    = sf::Color(80, 200, 255);
        }
        win.draw(lamLine);

        // Type-III λ
        const double R3_MIN = 1.5, R3_MAX = 3.5;
        sf::VertexArray lamLine3(sf::LineStrip, L_STEPS);
        for (int i = 0; i < L_STEPS; ++i) {
            double r = R3_MIN + (R3_MAX - R3_MIN) * i / L_STEPS;
            double l = lyapunovTypeIII(r);
            double sx = PAD + (i * (WIDTH - PAD*2)) / L_STEPS;
            double sy = lyap_y0 + 15 + (0.5 - l / 2.0) * lyap_h_px;
            sy = max(lyap_y0 + 15.0, min(lyap_y0 + LYAP_H - 5.0, sy));
            lamLine3[i].position = sf::Vector2f(sx, sy);
            lamLine3[i].color    = sf::Color(255, 120, 80);
        }
        win.draw(lamLine3);

        // 图例
        sf::CircleShape dot1(4), dot2(4);
        dot1.setFillColor(sf::Color(80, 200, 255));
        dot1.setPosition(PAD + 5, lyap_y0 + LYAP_H - 15);
        dot2.setFillColor(sf::Color(255, 120, 80));
        dot2.setPosition(PAD + 80, lyap_y0 + LYAP_H - 15);
        win.draw(dot1); win.draw(dot2);

        sf::Text leg;
        leg.setFont(font);
        leg.setString("Type-I (r=0~0.01)          Type-III (r=1.5~3.5)");
        leg.setCharacterSize(10);
        leg.setFillColor(sf::Color(150, 150, 200));
        leg.setPosition(PAD + 15, lyap_y0 + LYAP_H - 18);
        win.draw(leg);

        // ── Bifurcation Diagrams ─────────────────────
        sf::RectangleShape bifaBox(sf::Vector2f(bifa_w, bifa_h));
        bifaBox.setPosition(PAD, bifa_y0);
        bifaBox.setFillColor(sf::Color(8, 8, 22));
        bifaBox.setOutlineColor(sf::Color(40, 40, 80));
        bifaBox.setOutlineThickness(1);
        win.draw(bifaBox);

        sf::RectangleShape bifaBox2(sf::Vector2f(bifa_w, bifa_h));
        bifaBox2.setPosition(bifa2_x, bifa_y0);
        bifaBox2.setFillColor(sf::Color(22, 8, 8));
        bifaBox2.setOutlineColor(sf::Color(80, 40, 40));
        bifaBox2.setOutlineThickness(1);
        win.draw(bifaBox2);

        sf::Text biLabel1, biLabel2;
        biLabel1.setFont(font); biLabel2.setFont(font);
        biLabel1.setString("Type-I Bifurcation  r∈[0, 0.01]");
        biLabel2.setString("Type-III Bifurcation  r∈[1.5, 3.5]");
        biLabel1.setCharacterSize(12); biLabel2.setCharacterSize(12);
        biLabel1.setFillColor(sf::Color(80, 200, 255));
        biLabel2.setFillColor(sf::Color(255, 120, 80));
        biLabel1.setPosition(PAD + 5, bifa_y0 + 5);
        biLabel2.setPosition(bifa2_x + 5, bifa_y0 + 5);
        win.draw(biLabel1); win.draw(biLabel2);

        drawBifurcationDiagram(win, PAD, bifa_y0 + 20, bifa_w, bifa_h - 25, 1);
        drawBifurcationDiagram(win, bifa2_x, bifa_y0 + 20, bifa_w, bifa_h - 25, 2);

        // ── 统计信息 ─────────────────────────────────
        auto [lam, burst] = stats(seq_cur, 0.05);
        ostringstream oss;
        oss << fixed << setprecision(4);
        oss << "Type-I层流率: " << (100.0*lam/(lam+burst)) << "%"
            << " | Type-III Lyapunov(2.6): " << lyapunovTypeIII(2.6)
            << " | 临界r≈2.5: " << lyapunovTypeIII(2.5);
        sf::Text info;
        info.setFont(font);
        info.setString(oss.str());
        info.setCharacterSize(11);
        info.setFillColor(sf::Color(120, 120, 160));
        info.setPosition(PAD, HEIGHT - BOT_PAD);
        win.draw(info);

        win.display();
    }
    return 0;
}
