/*
 * main.cpp  —  Gomoku 42  (SFML 2.x graphical interface)
 *
 * Build:   make
 * Run:     ./Gomoku
 *
 * Requires SFML 2.5+
 *   Ubuntu/Debian:  sudo apt-get install libsfml-dev
 *   macOS:          brew install sfml
 */

#include "engine.hpp"
#include <SFML/Graphics.hpp>
#include <SFML/System.hpp>
#include <thread>
#include <atomic>
#include <mutex>
#include <string>
#include <sstream>

// ── Layout constants ──────────────────────────────────────────────────────────

static constexpr int WIN_W      = 1000;
static constexpr int WIN_H      = 760;
static constexpr int MARGIN     = 44;          // board outer margin
static constexpr int BOARD_PX   = 646;         // board square pixel size
static constexpr float CELL     = (float)BOARD_PX / (N - 1);
static constexpr float STONE_R  = CELL * 0.46f;
static constexpr int PANEL_X    = MARGIN + BOARD_PX + 30;
static constexpr int PANEL_W    = WIN_W - PANEL_X - 20;

// ── Colors ───────────────────────────────────────────────────────────────────

static const sf::Color C_BG        (18, 18, 20);
static const sf::Color C_BOARD     (186, 140, 79);
static const sf::Color C_GRID      (120,  82, 40);
static const sf::Color C_DOT       ( 80,  48, 20);
static const sf::Color C_BLACK_S   ( 22,  22, 22);
static const sf::Color C_BLACK_H   ( 80,  80, 80);  // highlight
static const sf::Color C_WHITE_S   (240, 236, 225);
static const sf::Color C_WHITE_H   (255, 255, 255);
static const sf::Color C_LAST_MV   (220,  60,  60, 200);
static const sf::Color C_HOVER     (255, 255, 255,  70);
static const sf::Color C_TEXT      (220, 210, 190);
static const sf::Color C_TEXT_DIM  (140, 120,  90);
static const sf::Color C_GOLD      (200, 160,  60);
static const sf::Color C_PANEL_BG  ( 28,  26,  30);
static const sf::Color C_PANEL_SEP ( 55,  50,  60);
static const sf::Color C_BTN       ( 50,  44,  56);
static const sf::Color C_BTN_HOV   ( 75,  66,  85);
static const sf::Color C_WIN_OVER  (  0,   0,   0, 180);

// ── Game state machine ────────────────────────────────────────────────────────

enum class Phase { PLAYING, AI_THINKING, GAME_OVER };

struct Game {
    State      state;
    int        humanPlayer  = WHITE;
    int        aiPlayer     = BLACK;
    Phase      phase        = Phase::PLAYING;
    int        winner       = 0;
    std::string winMsg;
    int        lastX = -1, lastY = -1;
    int        hoverX = -1, hoverY = -1;

    // AI background thread
    std::atomic<bool>     aiDone{false};
    AIResult              aiResult{};
    std::thread           aiThread;
    long                  aiMs = 0;
    int                   aiDepth = 0;

    // History for panel display
    struct HistEntry { int8_t x,y; int player; };
    std::vector<HistEntry> history;

    bool isHumanTurn() const {
        return phase == Phase::PLAYING;
    }

    void startAI() {
        phase = Phase::AI_THINKING;
        aiDone.store(false);
        if (aiThread.joinable()) aiThread.join();
        aiThread = std::thread([this]{
            aiResult = findBestMove(state, aiPlayer);
            aiDone.store(true);
        });
    }

    void applyAIMove() {
        auto& r = aiResult;
        state.hash ^= ZOB[r.x][r.y][aiPlayer];
        state.board[r.x][r.y] = aiPlayer;
        auto caps = applyCaptures(state, r.x, r.y, aiPlayer);
        (void)caps;
        lastX = r.x; lastY = r.y;
        aiMs    = r.ms;
        aiDepth = r.depth_reached;
        history.push_back({(int8_t)r.x,(int8_t)r.y,aiPlayer});
        if (isWin(state,r.x,r.y,aiPlayer)){
            phase  = Phase::GAME_OVER;
            winner = aiPlayer;
            winMsg = "Black (AI) wins!";
        } else {
            phase = Phase::PLAYING;
        }
    }

    void humanMove(int x, int y) {
        if (!isLegal(state,x,y,humanPlayer)) return;
        state.hash ^= ZOB[x][y][humanPlayer];
        state.board[x][y] = humanPlayer;
        auto caps = applyCaptures(state,x,y,humanPlayer);
        (void)caps;
        lastX = x; lastY = y;
        history.push_back({(int8_t)x,(int8_t)y,humanPlayer});
        if (isWin(state,x,y,humanPlayer)){
            phase  = Phase::GAME_OVER;
            winner = humanPlayer;
            winMsg = "White (You) win!";
        } else {
            startAI();
        }
    }

    void newGame() {
        if (aiThread.joinable()) { aiDone.store(true); aiThread.join(); }
        state.reset();
        phase   = Phase::PLAYING;
        winner  = 0;
        lastX = lastY = -1;
        hoverX = hoverY = -1;
        aiMs    = 0;
        aiDepth = 0;
        history.clear();
        winMsg.clear();
        startAI();   // AI (Black) goes first
    }

    ~Game() { if (aiThread.joinable()) { aiDone.store(true); aiThread.join(); } }
};

// ── Coordinate helpers ────────────────────────────────────────────────────────

inline sf::Vector2f boardPos(int x, int y) {
    return { MARGIN + y * CELL, MARGIN + x * CELL };
}

inline bool screenToBoard(float sx, float sy, int& bx, int& by) {
    float fx = (sy - MARGIN) / CELL;
    float fy = (sx - MARGIN) / CELL;
    bx = (int)std::round(fx);
    by = (int)std::round(fy);
    if (!inB(bx,by)) return false;
    // Must be close enough to a grid intersection
    float px = MARGIN + by*CELL, py = MARGIN + bx*CELL;
    float d = std::hypot(sx-px, sy-py);
    return d < CELL * 0.45f;
}

// ── Drawing helpers ───────────────────────────────────────────────────────────

static void drawRoundedRect(sf::RenderWindow& w, float x, float y,
                            float ww, float hh, float r,
                            sf::Color fill, sf::Color outline={0,0,0,0}, float ot=0) {
    sf::RectangleShape rect({ww - 2*r, hh});
    rect.setPosition(x+r, y);
    rect.setFillColor(fill);
    w.draw(rect);
    sf::RectangleShape rect2({ww, hh - 2*r});
    rect2.setPosition(x, y+r);
    rect2.setFillColor(fill);
    w.draw(rect2);
    struct Corner { float cx,cy; };
    Corner corners[4]={ {x+r,y+r},{x+ww-r,y+r},{x+r,y+hh-r},{x+ww-r,y+hh-r} };
    for (auto& c : corners) {
        sf::CircleShape circ(r);
        circ.setOrigin(r,r);
        circ.setPosition(c.cx,c.cy);
        circ.setFillColor(fill);
        w.draw(circ);
    }
    if (ot > 0) {
        sf::RectangleShape ol({ww,hh});
        ol.setPosition(x,y);
        ol.setFillColor(sf::Color::Transparent);
        ol.setOutlineColor(outline);
        ol.setOutlineThickness(ot);
        w.draw(ol);
    }
}

static void drawStone(sf::RenderWindow& w, float cx, float cy, int player) {
    float r = STONE_R;
    sf::Color base = (player==BLACK) ? C_BLACK_S : C_WHITE_S;
    sf::Color hi   = (player==BLACK) ? C_BLACK_H : C_WHITE_H;

    // Shadow
    sf::CircleShape shadow(r + 1.5f);
    shadow.setOrigin(r+1.5f, r+1.5f);
    shadow.setPosition(cx+2.f, cy+2.f);
    shadow.setFillColor({0,0,0,90});
    w.draw(shadow);

    // Main stone
    sf::CircleShape stone(r);
    stone.setOrigin(r, r);
    stone.setPosition(cx, cy);
    stone.setFillColor(base);
    w.draw(stone);

    // Highlight
    sf::CircleShape hl(r * 0.38f);
    hl.setOrigin(r*0.38f, r*0.38f);
    hl.setPosition(cx - r*0.24f, cy - r*0.26f);
    hl.setFillColor(sf::Color(hi.r, hi.g, hi.b, player==BLACK ? 100 : 180));
    w.draw(hl);
}

static void drawText(sf::RenderWindow& w, const sf::Font& font,
                     const std::string& str, float x, float y,
                     unsigned size, sf::Color color,
                     bool bold=false) {
    sf::Text t(str, font, size);
    t.setPosition(x, y);
    t.setFillColor(color);
    if (bold) t.setStyle(sf::Text::Bold);
    w.draw(t);
}

// ── Panel button ─────────────────────────────────────────────────────────────

struct Button {
    sf::FloatRect rect;
    std::string   label;
    bool          hovered = false;

    void draw(sf::RenderWindow& w, const sf::Font& f) const {
        sf::Color fill = hovered ? C_BTN_HOV : C_BTN;
        drawRoundedRect(w, rect.left, rect.top, rect.width, rect.height, 6, fill,
                        C_PANEL_SEP, 0.8f);
        sf::Text t(label, f, 14);
        t.setFillColor(C_TEXT);
        sf::FloatRect tb = t.getLocalBounds();
        t.setPosition(rect.left + (rect.width - tb.width)/2 - tb.left,
                      rect.top  + (rect.height - tb.height)/2 - tb.top);
        w.draw(t);
    }

    bool contains(float x, float y) const { return rect.contains(x, y); }
};

// ── Main ─────────────────────────────────────────────────────────────────────

int main() {
    initZobrist();
    std::memset(g_tt, 0, sizeof(g_tt));

    sf::RenderWindow window(sf::VideoMode(WIN_W, WIN_H), "Gomoku  —  42 Project",
                            sf::Style::Close | sf::Style::Titlebar);
    window.setFramerateLimit(60);

    sf::Font font;
    bool fontLoaded = false;
    // Try common system font paths
    for (auto& path : {
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
            "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
            "/System/Library/Fonts/Helvetica.ttc",
            "/Library/Fonts/Arial.ttf",
            "arial.ttf"}) {
        if (font.loadFromFile(path)) { fontLoaded = true; break; }
    }
    // If no font found, SFML will use its default
    (void)fontLoaded;

    Game game;
    game.startAI();   // AI (Black) opens

    Button btnNew;
    btnNew.rect  = { (float)PANEL_X, WIN_H - 68.f, (float)PANEL_W, 38.f };
    btnNew.label = "New Game";

    Button btnHint;
    btnHint.rect  = { (float)PANEL_X, WIN_H - 114.f, (float)PANEL_W, 38.f };
    btnHint.label = "Hint";

    sf::Clock clock;

    while (window.isOpen()) {

        // ── Poll AI result ────────────────────────────────────────────────────
        if (game.phase == Phase::AI_THINKING && game.aiDone.load()) {
            if (game.aiThread.joinable()) game.aiThread.join();
            game.applyAIMove();
        }

        // ── Events ────────────────────────────────────────────────────────────
        sf::Event ev;
        while (window.pollEvent(ev)) {
            if (ev.type == sf::Event::Closed) {
                window.close(); break;
            }

            if (ev.type == sf::Event::MouseMoved) {
                float mx = ev.mouseMove.x, my = ev.mouseMove.y;
                screenToBoard(mx, my, game.hoverX, game.hoverY);
                btnNew.hovered  = btnNew.contains(mx,my);
                btnHint.hovered = btnHint.contains(mx,my);
            }

            if (ev.type == sf::Event::MouseButtonPressed &&
                ev.mouseButton.button == sf::Mouse::Left) {
                float mx = ev.mouseButton.x, my = ev.mouseButton.y;

                if (btnNew.contains(mx,my)) {
                    game.newGame();
                    continue;
                }
                if (btnHint.contains(mx,my) && game.isHumanTurn()) {
                    // Compute and show hint without committing
                    game.startAI();
                    continue;
                }
                if (game.isHumanTurn() && game.phase == Phase::PLAYING) {
                    int bx,by;
                    if (screenToBoard(mx,my,bx,by))
                        game.humanMove(bx,by);
                }
            }

            if (ev.type == sf::Event::KeyPressed &&
                ev.key.code == sf::Keyboard::N) {
                game.newGame();
            }
        }

        // ── Draw ──────────────────────────────────────────────────────────────
        window.clear(C_BG);

        // Board background
        {
            sf::RectangleShape boardBg({(float)BOARD_PX + MARGIN*0.6f,
                                        (float)BOARD_PX + MARGIN*0.6f});
            boardBg.setPosition(MARGIN*0.7f, MARGIN*0.7f);
            boardBg.setFillColor(C_BOARD);
            boardBg.setOutlineColor({100,65,20});
            boardBg.setOutlineThickness(2);
            window.draw(boardBg);
        }

        // Grid lines
        for (int i=0; i<N; i++) {
            float px = MARGIN + i*CELL, py = MARGIN + i*CELL;
            sf::Vertex hline[2] = {
                {{MARGIN, py},{C_GRID}},
                {{MARGIN+(N-1)*CELL, py},{C_GRID}} };
            sf::Vertex vline[2] = {
                {{px, MARGIN},{C_GRID}},
                {{px, MARGIN+(N-1)*CELL},{C_GRID}} };
            window.draw(hline, 2, sf::Lines);
            window.draw(vline, 2, sf::Lines);
        }

        // Star points (standard 19x19: 3,9,15)
        for (int px : {3,9,15}) for (int py : {3,9,15}) {
            sf::CircleShape dot(3.5f);
            dot.setOrigin(3.5f,3.5f);
            auto p=boardPos(px,py);
            dot.setPosition(p);
            dot.setFillColor(C_DOT);
            window.draw(dot);
        }

        // Board coordinates
        for (int i=0; i<N; i++) {
            std::string col(1, (char)('A'+i));
            std::string row = std::to_string(i+1);
            auto p = boardPos(i, 0);
            drawText(window, font, col, MARGIN + i*CELL - 5, MARGIN - 22, 12, C_TEXT_DIM);
            drawText(window, font, row, MARGIN - (i>=9?22:17), MARGIN + i*CELL - 7, 12, C_TEXT_DIM);
        }

        // Hover preview
        if (game.isHumanTurn() && inB(game.hoverX, game.hoverY)
            && game.state.board[game.hoverX][game.hoverY] == EMPTY) {
            auto p = boardPos(game.hoverX, game.hoverY);
            sf::CircleShape hov(STONE_R);
            hov.setOrigin(STONE_R,STONE_R);
            hov.setPosition(p);
            hov.setFillColor(C_HOVER);
            window.draw(hov);
        }

        // Stones
        for (int x=0;x<N;x++) for (int y=0;y<N;y++) {
            int p = game.state.board[x][y];
            if (!p) continue;
            auto pos = boardPos(x,y);
            drawStone(window, pos.x, pos.y, p);

            // Last move ring
            if (x==game.lastX && y==game.lastY) {
                sf::CircleShape ring(STONE_R*0.38f);
                ring.setOrigin(STONE_R*0.38f, STONE_R*0.38f);
                ring.setPosition(pos);
                ring.setFillColor(C_LAST_MV);
                window.draw(ring);
            }
        }

        // ── Right panel ────────────────────────────────────────────────────────
        float px = PANEL_X, pw = PANEL_W;
        drawRoundedRect(window, px-6, 8, pw+12, WIN_H-16, 10, C_PANEL_BG,
                        C_PANEL_SEP, 0.5f);

        // Title
        drawText(window,font,"GOMOKU", px+8, 22, 22, C_GOLD, true);
        drawText(window,font,"42 Project", px+8, 50, 12, C_TEXT_DIM);

        // Separator
        sf::RectangleShape sep({pw-4.f,0.5f});
        sep.setPosition(px, 74);
        sep.setFillColor(C_PANEL_SEP);
        window.draw(sep);

        // Turn indicator
        float ty = 84;
        std::string turnStr;
        sf::Color turnCol;
        if (game.phase == Phase::GAME_OVER) {
            turnStr = "GAME OVER";
            turnCol = C_GOLD;
        } else if (game.phase == Phase::AI_THINKING) {
            float t = clock.getElapsedTime().asSeconds();
            int dots = (int)(t*2) % 4;
            turnStr = "AI thinking" + std::string(dots,'.');
            turnCol = {180,160,100};
        } else {
            turnStr = "Your turn (White)";
            turnCol = C_TEXT;
        }
        drawText(window,font,turnStr, px+8, ty, 14, turnCol, true);

        // Stone previews for players
        ty += 34;
        drawStone(window, px+16, ty+10, BLACK);
        drawText(window,font,"Black  (AI)", px+32, ty, 13, C_TEXT);
        ty += 28;
        drawStone(window, px+16, ty+10, WHITE);
        drawText(window,font,"White  (You)", px+32, ty, 13, C_TEXT);

        // Separator
        sep.setPosition(px, ty+30);
        window.draw(sep);
        ty += 40;

        // Captures
        drawText(window,font,"CAPTURES", px+8, ty, 11, C_TEXT_DIM, true);
        ty += 20;

        auto capsStr = [&](int player, const std::string& label) {
            std::string s = label + ":  " +
                std::to_string(game.state.caps[player]) + " / 5 pairs";
            sf::Color col = (game.state.caps[player] >= WIN_PAIRS-1) ?
                sf::Color(220,80,60) : C_TEXT;
            drawText(window,font,s, px+8, ty, 13, col);
            ty += 18;
        };
        capsStr(BLACK,"Black");
        capsStr(WHITE,"White");

        // Separator
        sep.setPosition(px, ty+6);
        window.draw(sep);
        ty += 16;

        // AI stats
        drawText(window,font,"AI STATS", px+8, ty, 11, C_TEXT_DIM, true);
        ty += 20;

        if (game.aiMs > 0) {
            drawText(window,font,"Time:  " + std::to_string(game.aiMs)+"ms",
                     px+8, ty, 13, C_TEXT); ty+=18;
            drawText(window,font,"Depth: " + std::to_string(game.aiDepth),
                     px+8, ty, 13, C_TEXT); ty+=18;
        } else {
            drawText(window,font,"--", px+8, ty, 13, C_TEXT_DIM); ty+=18;
        }

        // Separator
        sep.setPosition(px, ty+4);
        window.draw(sep);
        ty += 14;

        // Move history (last 14 moves)
        drawText(window,font,"MOVES", px+8, ty, 11, C_TEXT_DIM, true);
        ty += 20;
        int start = std::max(0,(int)game.history.size()-14);
        for (int i=(int)game.history.size()-1;
             i>=start && ty < WIN_H-130; i--) {
            auto& h = game.history[i];
            std::string mv = std::string(1,(char)('A'+h.y)) +
                             std::to_string(h.x+1);
            std::string full = std::to_string(i+1)+". "+
                (h.player==BLACK?"X":"O")+" "+mv;
            bool isLast = (i==(int)game.history.size()-1);
            drawText(window,font,full, px+8, ty, 12,
                     isLast ? C_TEXT : C_TEXT_DIM, isLast);
            ty += 16;
        }

        // Buttons
        btnNew.draw(window,font);
        btnHint.draw(window,font);

        // ── Game over overlay ──────────────────────────────────────────────────
        if (game.phase == Phase::GAME_OVER) {
            sf::RectangleShape ov({(float)BOARD_PX+MARGIN*0.6f,
                                   (float)BOARD_PX+MARGIN*0.6f});
            ov.setPosition(MARGIN*0.7f, MARGIN*0.7f);
            ov.setFillColor(C_WIN_OVER);
            window.draw(ov);

            sf::Text msg(game.winMsg, font, 34);
            msg.setStyle(sf::Text::Bold);
            msg.setFillColor(C_GOLD);
            sf::FloatRect mb=msg.getLocalBounds();
            msg.setPosition(MARGIN*0.7f+(BOARD_PX+MARGIN*0.6f-mb.width)/2 - mb.left,
                            MARGIN*0.7f+(BOARD_PX+MARGIN*0.6f-mb.height)/2 - mb.top);
            window.draw(msg);

            sf::Text sub("Press N or click New Game to play again", font, 15);
            sub.setFillColor(C_TEXT);
            sf::FloatRect sb=sub.getLocalBounds();
            sub.setPosition(MARGIN*0.7f+(BOARD_PX+MARGIN*0.6f-sb.width)/2 - sb.left,
                            msg.getPosition().y + 50);
            window.draw(sub);
        }

        window.display();
    }
    return 0;
}