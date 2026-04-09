/*
 * Gomoku.cpp  —  42 Project (spec v3.3), terminal edition
 *
 *  Rules
 *  ─────
 *  • 19×19 board
 *  • 5 or more aligned = win
 *  • Pente captures (flank an opponent pair → remove it; 5 pairs = win)
 *  • Endgame capture check
 *  • No double-threes (capture-induced double-threes are allowed)
 *
 *  AI
 *  ──
 *  • Iterative deepening minimax, α-β pruning, up to depth 10
 *  • Zobrist transposition table (4 M entries)
 *  • Move ordering: immediate wins/blocks → captures → threat score
 *  • Candidate pruning: radius-2 neighbourhood of existing stones
 *  • Hard time limit 450 ms per move
 *
 *  Build
 *  ─────
 *  g++ -std=c++17 -O2 -o Gomoku Gomoku.cpp
 *  ./Gomoku
 */

#include <iostream>
#include <iomanip>
#include <string>
#include <array>
#include <vector>
#include <algorithm>
#include <chrono>
#include <cstring>
#include <cstdint>
#include <cassert>
#include <cmath>

// ─────────────────────────────── constants ────────────────────────────────────

static constexpr int N            = 19;
static constexpr int EMPTY        = 0;
static constexpr int BLACK        = 1;   // AI  (maximiser)
static constexpr int WHITE        = 2;   // Human (minimiser)
static constexpr int WIN_ALIGN    = 5;
static constexpr int WIN_PAIRS    = 5;   // captured pairs to win
static constexpr int MAX_DEPTH    = 10;
static constexpr int TIME_LIMIT   = 450; // ms
static constexpr int MAX_CANDS    = 20;
static constexpr int RADIUS       = 2;
static constexpr int INF          = 1'000'000'000;
static constexpr int WIN_SCORE    = 100'000'000;

static constexpr int DX[4] = { 1, 0, 1,  1 };
static constexpr int DY[4] = { 0, 1, 1, -1 };

using Board = std::array<std::array<int8_t, N>, N>;

inline bool inB(int x, int y) {
    return (unsigned)x < (unsigned)N && (unsigned)y < (unsigned)N;
}

// ─────────────────────────────── Zobrist ─────────────────────────────────────

static uint64_t ZOB[N][N][3];
static uint64_t ZOB_CAPS[2][WIN_PAIRS + 2];

static void initZobrist() {
    uint64_t s = 0xDEADBEEFCAFEBABEULL;
    auto rng = [&]{ s^=s<<13; s^=s>>7; s^=s<<17; return s; };
    for (int x=0;x<N;x++) for (int y=0;y<N;y++)
        for (int p=0;p<=2;p++) ZOB[x][y][p]=rng();
    for (int p=0;p<2;p++) for (int c=0;c<=WIN_PAIRS+1;c++) ZOB_CAPS[p][c]=rng();
}

// ─────────────────────────────── state ───────────────────────────────────────

struct State {
    Board    board{};
    int      caps[3]{};   // caps[BLACK], caps[WHITE]
    uint64_t hash = 0;
};

// ─────────────────────────────── helpers ─────────────────────────────────────

static int countDir(const Board& b, int x, int y, int dx, int dy, int pl) {
    int n=0;
    for (int s=1; s<N; s++) {
        int nx=x+s*dx, ny=y+s*dy;
        if (!inB(nx,ny)||b[nx][ny]!=pl) break;
        n++;
    }
    return n;
}

static bool hasAlignAt(const Board& b, int x, int y, int pl) {
    for (int d=0; d<4; d++)
        if (1+countDir(b,x,y, DX[d], DY[d],pl)
            +countDir(b,x,y,-DX[d],-DY[d],pl) >= WIN_ALIGN) return true;
    return false;
}

static bool boardHasAlign(const Board& b, int pl) {
    for (int x=0;x<N;x++) for (int y=0;y<N;y++)
        if (b[x][y]==pl && hasAlignAt(b,x,y,pl)) return true;
    return false;
}

// ─────────────────────────────── captures ────────────────────────────────────

struct CapUndo { int8_t x1,y1,x2,y2; };

static std::vector<CapUndo> applyCaptures(State& s, int x, int y, int pl) {
    int opp=3-pl;
    std::vector<CapUndo> res;
    for (int d=0; d<4; d++) for (int sg : {1,-1}) {
        int ddx=DX[d]*sg, ddy=DY[d]*sg;
        int x1=x+ddx,y1=y+ddy, x2=x+2*ddx,y2=y+2*ddy, x3=x+3*ddx,y3=y+3*ddy;
        if (!inB(x3,y3)) continue;
        if (s.board[x1][y1]==opp && s.board[x2][y2]==opp && s.board[x3][y3]==pl) {
            s.hash ^= ZOB[x1][y1][opp]^ZOB[x2][y2][opp];
            s.hash ^= ZOB_CAPS[pl-1][s.caps[pl]];
            s.board[x1][y1]=EMPTY; s.board[x2][y2]=EMPTY;
            s.caps[pl]++;
            s.hash ^= ZOB_CAPS[pl-1][s.caps[pl]];
            res.push_back({(int8_t)x1,(int8_t)y1,(int8_t)x2,(int8_t)y2});
        }
    }
    return res;
}

static void undoCaptures(State& s, int pl, const std::vector<CapUndo>& caps) {
    int opp=3-pl;
    for (auto& c : caps) {
        s.hash ^= ZOB_CAPS[pl-1][s.caps[pl]];
        s.caps[pl]--;
        s.hash ^= ZOB_CAPS[pl-1][s.caps[pl]];
        s.board[c.x1][c.y1]=opp; s.board[c.x2][c.y2]=opp;
        s.hash ^= ZOB[c.x1][c.y1][opp]^ZOB[c.x2][c.y2][opp];
    }
}

// ─────────────────────────── endgame capture check ───────────────────────────

static bool canBreakAlignment(const State& s, int winner, int opp, int ax, int ay) {
    for (int d=0; d<4; d++) {
        if (1+countDir(s.board,ax,ay, DX[d], DY[d],winner)
            +countDir(s.board,ax,ay,-DX[d],-DY[d],winner) < WIN_ALIGN) continue;
        for (int x=0;x<N;x++) for (int y=0;y<N;y++) {
            if (s.board[x][y]!=EMPTY) continue;
            State tmp=s;
            tmp.board[x][y]=opp;
            auto caps=applyCaptures(tmp,x,y,opp);
            if (!caps.empty()
                && !hasAlignAt(tmp.board,ax,ay,winner)
                && !boardHasAlign(tmp.board,winner))
                return true;
        }
        break;
    }
    return false;
}

static bool isWin(const State& s, int x, int y, int pl) {
    if (s.caps[pl] >= WIN_PAIRS) return true;
    if (!hasAlignAt(s.board,x,y,pl)) return false;
    return !canBreakAlignment(s,pl,3-pl,x,y);
}

// ─────────────────────────────── free-threes ─────────────────────────────────

static bool isFreeThreeDir(const Board& b, int x, int y,
                            int dx, int dy, int pl) {
    int opp=3-pl;
    auto cell=[&](int i)->int {
        int nx=x+i*dx, ny=y+i*dy;
        if (!inB(nx,ny)) return -1;
        return b[nx][ny];
    };
    // pattern _XXX_
    for (int a=-4; a<=0; a++) {
        int mine=0; bool blocked=false;
        for (int i=a; i<=a+4; i++) {
            int c=cell(i);
            if (c==-1||c==opp){blocked=true;break;}
            if (c==pl) mine++;
        }
        if (!blocked && mine==3 && cell(a-1)==EMPTY && cell(a+5)==EMPTY)
            return true;
    }
    // pattern _X_XX_ / _XX_X_
    for (int a=-5; a<=0; a++) {
        int mine=0,gaps=0; bool blocked=false;
        for (int i=a; i<=a+5; i++) {
            int c=cell(i);
            if (c==-1||c==opp){blocked=true;break;}
            if (c==pl) mine++; else gaps++;
        }
        if (!blocked && mine==3 && gaps==3
            && cell(a-1)==EMPTY && cell(a+6)==EMPTY)
            return true;
    }
    return false;
}

static int countFreeThrees(const Board& b, int x, int y, int pl) {
    int n=0;
    for (int d=0;d<4;d++)
        if (isFreeThreeDir(b,x,y,DX[d],DY[d],pl)) n++;
    return n;
}

static bool isLegal(State& s, int x, int y, int pl) {
    if (!inB(x,y)||s.board[x][y]!=EMPTY) return false;
    s.hash^=ZOB[x][y][pl]; s.board[x][y]=pl;
    auto caps=applyCaptures(s,x,y,pl);
    bool capMade=!caps.empty();
    int ft=capMade?0:countFreeThrees(s.board,x,y,pl);
    undoCaptures(s,pl,caps);
    s.board[x][y]=EMPTY; s.hash^=ZOB[x][y][pl];
    return ft<2;
}

// ─────────────────────────────── evaluation ──────────────────────────────────

static int scoreWindow5(const int w[5]) {
    int sc=0;
    for (int pl : {BLACK,WHITE}) {
        int opp=3-pl, mine=0, theirs=0;
        for (int k=0;k<5;k++) {
            if      (w[k]==pl)  mine++;
            else if (w[k]==opp) theirs++;
        }
        if (theirs) continue;
        int pts=0;
        if      (mine==5) pts=1'000'000;
        else if (mine==4) pts=   10'000;
        else if (mine==3) pts=    1'000;
        else if (mine==2) pts=      100;
        else if (mine==1) pts=       10;
        sc += (pl==BLACK ? pts : -pts);
    }
    return sc;
}

static int scoreLine(const Board& b, int sx, int sy, int dx, int dy) {
    int buf[N], len=0;
    for (int s=0;;s++) {
        int nx=sx+s*dx, ny=sy+s*dy;
        if (!inB(nx,ny)) break;
        buf[len++]=b[nx][ny];
    }
    if (len<5) return 0;
    int sc=0;
    for (int i=0;i<=len-5;i++) sc+=scoreWindow5(buf+i);
    return sc;
}

static int evaluate(const State& s) {
    int sc=(s.caps[BLACK]-s.caps[WHITE])*4'000;
    for (int x=0;x<N;x++) sc+=scoreLine(s.board,x,0,0,1);
    for (int y=0;y<N;y++) sc+=scoreLine(s.board,0,y,1,0);
    for (int x=0;x<N;x++) sc+=scoreLine(s.board,x,0,1,1);
    for (int y=1;y<N;y++) sc+=scoreLine(s.board,0,y,1,1);
    for (int x=0;x<N;x++) sc+=scoreLine(s.board,x,N-1,1,-1);
    for (int y=0;y<N-1;y++) sc+=scoreLine(s.board,0,y,1,-1);
    return sc;
}

static int quickScore(const Board& b, int x, int y, int pl) {
    int sc=0;
    for (int d=0;d<4;d++) {
        int cnt=1+countDir(b,x,y, DX[d], DY[d],pl)
                 +countDir(b,x,y,-DX[d],-DY[d],pl);
        sc+=(1<<cnt);
    }
    return sc;
}

// ─────────────────────────────── candidates ──────────────────────────────────

struct Move { int8_t x,y; int score; };

static std::vector<Move> candidates(State& s, int pl) {
    bool any=false;
    for (int x=0;x<N&&!any;x++)
        for (int y=0;y<N;y++) if (s.board[x][y]){any=true;break;}
    if (!any) return {{{(int8_t)(N/2),(int8_t)(N/2),0}}};

    bool near[N][N]={};
    for (int x=0;x<N;x++) for (int y=0;y<N;y++)
        if (s.board[x][y])
            for (int dx=-RADIUS;dx<=RADIUS;dx++)
            for (int dy=-RADIUS;dy<=RADIUS;dy++) {
                int nx=x+dx,ny=y+dy;
                if (inB(nx,ny)) near[nx][ny]=true;
            }

    int opp=3-pl;
    std::vector<Move> moves; moves.reserve(64);

    for (int x=0;x<N;x++) for (int y=0;y<N;y++) {
        if (!near[x][y]||s.board[x][y]) continue;
        if (!isLegal(s,x,y,pl)) continue;

        int sc=0;
        s.hash^=ZOB[x][y][pl]; s.board[x][y]=pl;
        auto caps=applyCaptures(s,x,y,pl);
        bool wins=(s.caps[pl]>=WIN_PAIRS)||hasAlignAt(s.board,x,y,pl);
        if (wins) { sc=1'000'000'000; }
        else {
            s.board[x][y]=opp;
            bool blocks=hasAlignAt(s.board,x,y,opp);
            if (blocks) { sc=500'000'000; }
            else {
                sc=(int)caps.size()*1'000'000;
                s.board[x][y]=pl;
                sc+=quickScore(s.board,x,y,pl)*100;
                s.board[x][y]=EMPTY;
            }
            s.board[x][y]=pl;
        }
        undoCaptures(s,pl,caps);
        s.board[x][y]=EMPTY; s.hash^=ZOB[x][y][pl];
        moves.push_back({(int8_t)x,(int8_t)y,sc});
    }

    std::sort(moves.begin(),moves.end(),[](const Move& a,const Move& b){
        return a.score>b.score;
    });
    if ((int)moves.size()>MAX_CANDS) moves.resize(MAX_CANDS);
    return moves;
}

// ─────────────────────────── transposition table ─────────────────────────────

enum TTFlag : uint8_t { EXACT, LOWER, UPPER };
struct TTEntry { uint64_t hash; int score; int8_t depth,bx,by; TTFlag flag; };
static constexpr int TT_SIZE = 1<<22; // 4 M entries
static TTEntry g_tt[TT_SIZE];

static void ttStore(uint64_t h, int d, int sc, TTFlag f, int bx, int by) {
    auto& e=g_tt[h&(TT_SIZE-1)];
    if (d>=e.depth||!e.hash)
        e={h,sc,(int8_t)d,(int8_t)bx,(int8_t)by,f};
}
static bool ttProbe(uint64_t h, int d, int a, int b,
                    int& sc, int& bx, int& by) {
    auto& e=g_tt[h&(TT_SIZE-1)];
    if (e.hash!=h) return false;
    bx=e.bx; by=e.by;
    if (e.depth>=d) {
        if (e.flag==EXACT)            { sc=e.score; return true; }
        if (e.flag==LOWER&&e.score>=b){ sc=e.score; return true; }
        if (e.flag==UPPER&&e.score<=a){ sc=e.score; return true; }
    }
    return false;
}

// ─────────────────────────────── minimax ─────────────────────────────────────

static auto   g_t0    = std::chrono::steady_clock::now();
static uint64_t g_nodes = 0;

static bool timeUp() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now()-g_t0).count() >= TIME_LIMIT;
}

static int minimax(State& s, int depth, int alpha, int beta,
                   bool maxing, int lx, int ly) {
    ++g_nodes;
    if (lx>=0) {
        int lp=maxing?WHITE:BLACK;
        if (isWin(s,lx,ly,lp))
            return (lp==BLACK?1:-1)*(WIN_SCORE+depth);
    }
    if (depth==0||timeUp()) return evaluate(s);

    int tbx=-1,tby=-1,tsc;
    if (ttProbe(s.hash,depth,alpha,beta,tsc,tbx,tby)) return tsc;

    int pl=maxing?BLACK:WHITE;
    auto moves=candidates(s,pl);
    if (moves.empty()) return evaluate(s);
    if (tbx>=0)
        for (int i=1;i<(int)moves.size();i++)
            if (moves[i].x==tbx&&moves[i].y==tby){ std::swap(moves[0],moves[i]); break; }

    int best=maxing?-INF:INF;
    int bx=moves[0].x,by=moves[0].y,origA=alpha;

    for (auto& m : moves) {
        if (timeUp()) break;
        s.hash^=ZOB[m.x][m.y][pl]; s.board[m.x][m.y]=pl;
        auto caps=applyCaptures(s,m.x,m.y,pl);
        int val=minimax(s,depth-1,alpha,beta,!maxing,m.x,m.y);
        undoCaptures(s,pl,caps);
        s.board[m.x][m.y]=EMPTY; s.hash^=ZOB[m.x][m.y][pl];
        if (maxing){ if(val>best){best=val;bx=m.x;by=m.y;} alpha=std::max(alpha,best); }
        else       { if(val<best){best=val;bx=m.x;by=m.y;} beta=std::min(beta,best);  }
        if (beta<=alpha) break;
    }
    TTFlag f=(best<=origA)?UPPER:(best>=beta?LOWER:EXACT);
    ttStore(s.hash,depth,best,f,bx,by);
    return best;
}

// ─────────────────────────── iterative deepening ─────────────────────────────

struct AIResult { int x,y,depth,score; long ms; };

static AIResult findBestMove(State& s, int aiPl) {
    g_t0=std::chrono::steady_clock::now();
    g_nodes=0;

    auto moves=candidates(s,aiPl);
    assert(!moves.empty());

    int bx=moves[0].x, by=moves[0].y;
    int finalSc=0, finalD=1;

    for (int d=1; d<=MAX_DEPTH; d++) {
        if (timeUp()) break;
        int alpha=-INF,beta=INF;
        int ibx=moves[0].x,iby=moves[0].y;
        int iterBest=(aiPl==BLACK)?-INF:INF;

        for (auto& m : moves) {
            if (timeUp()) break;
            s.hash^=ZOB[m.x][m.y][aiPl]; s.board[m.x][m.y]=aiPl;
            auto caps=applyCaptures(s,m.x,m.y,aiPl);
            int val=minimax(s,d-1,alpha,beta,aiPl!=BLACK,m.x,m.y);
            undoCaptures(s,aiPl,caps);
            s.board[m.x][m.y]=EMPTY; s.hash^=ZOB[m.x][m.y][aiPl];
            bool better=(aiPl==BLACK)?val>iterBest:val<iterBest;
            if (better){iterBest=val;ibx=m.x;iby=m.y;}
            if (aiPl==BLACK) alpha=std::max(alpha,val);
            else             beta=std::min(beta,val);
        }
        if (!timeUp()){ bx=ibx; by=iby; finalSc=iterBest; finalD=d; }

        // Print depth result
        std::cout << "  depth=" << std::setw(2) << d
                  << "  score=" << std::setw(10) << iterBest
                  << "  move=" << (char)('A'+iby) << (ibx+1)
                  << "  nodes=" << g_nodes << "\n";

        if (std::abs(finalSc)>=WIN_SCORE/2) break;
    }
    long ms=std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now()-g_t0).count();
    return {bx,by,finalD,finalSc,ms};
}

// ─────────────────────────────── display ─────────────────────────────────────

static void printBoard(const State& s, int lx=-1, int ly=-1) {
    std::cout << "\n    ";
    for (int y=0;y<N;y++) {
        char c=(char)('A'+y);
        std::cout << c;
        if (y<9) std::cout<<' '; else std::cout<<' ';
    }
    std::cout << "\n   +";
    for (int y=0;y<N;y++) std::cout<<"--";
    std::cout << "+\n";

    for (int x=0;x<N;x++) {
        std::cout << std::setw(2) << (x+1) << " |";
        for (int y=0;y<N;y++) {
            bool isLast=(x==lx&&y==ly);
            if      (s.board[x][y]==BLACK) std::cout<<(isLast?"[X":"·X");
            else if (s.board[x][y]==WHITE) std::cout<<(isLast?"[O":"·O");
            else                           std::cout<<"·.";
        }
        std::cout << "|\n";
    }
    std::cout << "   +";
    for (int y=0;y<N;y++) std::cout<<"--";
    std::cout << "+\n";
    std::cout << "  Captures — X(AI): " << s.caps[BLACK]
              << " pairs  |  O(You): " << s.caps[WHITE] << " pairs\n\n";
}

// ─────────────────────────────── input ───────────────────────────────────────

static bool parseMove(const std::string& in, int& row, int& col) {
    if (in.size() < 2) return false;
    col = std::toupper((unsigned char)in[0]) - 'A';
    try { row = std::stoi(in.substr(1)) - 1; }
    catch (...) { return false; }
    return inB(row, col);
}

// ─────────────────────────────── main ────────────────────────────────────────

int main() {
    initZobrist();
    std::memset(g_tt, 0, sizeof(g_tt));

    State s;

    std::cout << "╔══════════════════════════════════════╗\n"
              << "║   GOMOKU  —  42 Project  (v3.3)      ║\n"
              << "║   AI = X (Black)   You = O (White)   ║\n"
              << "║   Enter moves as e.g.  J10           ║\n"
              << "║   Type  q  to quit, r to restart     ║\n"
              << "╚══════════════════════════════════════╝\n\n";

    printBoard(s);

    while (true) {

        // ── AI move ───────────────────────────────────────────────────────────
        {
            std::cout << "AI is thinking...\n";
            auto r = findBestMove(s, BLACK);

            s.hash ^= ZOB[r.x][r.y][BLACK];
            s.board[r.x][r.y] = BLACK;
            auto caps = applyCaptures(s, r.x, r.y, BLACK);

            std::cout << "\n▶ AI plays " << (char)('A'+r.y) << (r.x+1);
            if (!caps.empty())
                std::cout << "  (captured " << caps.size() << " pair(s))";
            std::cout << "\n  ⏱  time: " << r.ms << " ms"
                      << "   depth: " << r.depth << "\n";
            printBoard(s, r.x, r.y);

            if (isWin(s, r.x, r.y, BLACK)) {
                std::cout << "★ AI (Black) wins!\n"; return 0;
            }
        }

        // ── Human move ────────────────────────────────────────────────────────
        for (;;) {
            std::cout << "Your move: ";
            std::string in;
            if (!(std::cin >> in)) return 0;
            if (in=="q"||in=="quit") { std::cout<<"Goodbye.\n"; return 0; }
            if (in=="r"||in=="restart") {
                s = State{};
                printBoard(s);
                break;  // re-enter outer loop so AI goes first
            }

            int row, col;
            if (!parseMove(in, row, col)) {
                std::cout << "Invalid format. Use column letter + row number, e.g. J10\n";
                continue;
            }
            if (s.board[row][col] != EMPTY) {
                std::cout << "Cell occupied. Try again.\n"; continue;
            }
            if (!isLegal(s, row, col, WHITE)) {
                std::cout << "Illegal move (would create a double-three). Try again.\n";
                continue;
            }

            s.hash ^= ZOB[row][col][WHITE];
            s.board[row][col] = WHITE;
            auto caps = applyCaptures(s, row, col, WHITE);

            if (!caps.empty())
                std::cout << "You captured " << caps.size() << " pair(s)!\n";
            printBoard(s, row, col);

            if (isWin(s, row, col, WHITE)) {
                std::cout << "★ You (White) win!\n"; return 0;
            }
            break;
        }
    }
}