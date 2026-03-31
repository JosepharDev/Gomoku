#pragma once
/*
 * engine.hpp  —  Gomoku 42 game logic (header-only)
 *
 * Rules: 19×19, 5-or-more wins, Pente captures, endgame-capture check,
 *        no-double-three, iterative-deepening minimax with α-β + TT.
 */

#include <array>
#include <vector>
#include <algorithm>
#include <cstring>
#include <chrono>
#include <cstdint>
#include <cassert>
#include <cmath>
#include <iostream>
#include <iomanip>

// ── Constants ────────────────────────────────────────────────────────────────

static constexpr int N           = 19;
static constexpr int EMPTY       = 0;
static constexpr int BLACK       = 1;  // maximiser
static constexpr int WHITE       = 2;  // minimiser
static constexpr int WIN_ALIGN   = 5;
static constexpr int WIN_PAIRS   = 5;  // 5 captured pairs = win
static constexpr int MAX_DEPTH   = 10; //10
static constexpr int TIME_LIMIT_MS = 450;
static constexpr int MAX_CANDS   = 20;
static constexpr int CAND_RADIUS = 2;
static constexpr int INF_SCORE   = 1'000'000'000;
static constexpr int WIN_SCORE   = 100'000'000;

static constexpr int DX[4] = {1, 0, 1,  1};
static constexpr int DY[4] = {0, 1, 1, -1};

using Board = std::array<std::array<int8_t, N>, N>;

inline bool inB(int x, int y) {
    return (unsigned)x < (unsigned)N && (unsigned)y < (unsigned)N;
}

// ── Zobrist ──────────────────────────────────────────────────────────────────

static uint64_t ZOB[N][N][3];
static uint64_t ZOB_CAPS[2][WIN_PAIRS + 2];
static bool     zobInit = false;

inline void initZobrist() {
    if (zobInit) return;
    zobInit = true;
    uint64_t s = 0xDEADBEEFCAFEBABEULL;
    auto rng = [&]() { s^=s<<13; s^=s>>7; s^=s<<17; return s; };
    for (int x=0;x<N;x++) for (int y=0;y<N;y++)
        for (int p=0;p<=2;p++) ZOB[x][y][p] = rng();
    for (int p=0;p<2;p++) for (int c=0;c<=WIN_PAIRS+1;c++) ZOB_CAPS[p][c] = rng();
}

// ── State ────────────────────────────────────────────────────────────────────

struct State {
    Board    board{};
    int      caps[3]{};   // caps[BLACK], caps[WHITE]
    uint64_t hash = 0;

    void reset() {
        board = {};
        caps[BLACK] = caps[WHITE] = 0;
        hash = 0;
    }
};

// ── Line helpers ─────────────────────────────────────────────────────────────

inline int countDir(const Board& b, int x, int y, int dx, int dy, int player) {
    int n = 0;
    for (int s=1; s<N; s++) {
        int nx=x+s*dx, ny=y+s*dy;
        if (!inB(nx,ny) || b[nx][ny]!=player) break;
        n++;
    }
    return n;
}

inline bool hasAlignAt(const Board& b, int x, int y, int player) {
    for (int d=0;d<4;d++)
        if (1 + countDir(b,x,y, DX[d], DY[d],player)
              + countDir(b,x,y,-DX[d],-DY[d],player) >= WIN_ALIGN) return true;
    return false;
}

inline bool boardHasAlign(const Board& b, int player) {
    for (int x=0;x<N;x++) for (int y=0;y<N;y++)
        if (b[x][y]==player && hasAlignAt(b,x,y,player)) return true;
    return false;
}

// ── Captures ─────────────────────────────────────────────────────────────────

struct CapUndo { int8_t x1,y1,x2,y2; };

inline std::vector<CapUndo> applyCaptures(State& s, int x, int y, int player) {
    int opp = 3-player;
    std::vector<CapUndo> result;
    for (int d=0;d<4;d++) for (int sg : {1,-1}) {
        int ddx=DX[d]*sg, ddy=DY[d]*sg;
        int x1=x+ddx, y1=y+ddy, x2=x+2*ddx, y2=y+2*ddy, x3=x+3*ddx, y3=y+3*ddy;
        if (!inB(x3,y3)) continue;
        if (s.board[x1][y1]==opp && s.board[x2][y2]==opp && s.board[x3][y3]==player) {
            s.hash ^= ZOB[x1][y1][opp] ^ ZOB[x2][y2][opp];
            s.hash ^= ZOB_CAPS[player-1][s.caps[player]];
            s.board[x1][y1] = EMPTY;
            s.board[x2][y2] = EMPTY;
            s.caps[player]++;
            s.hash ^= ZOB_CAPS[player-1][s.caps[player]];
            result.push_back({(int8_t)x1,(int8_t)y1,(int8_t)x2,(int8_t)y2});
        }
    }
    return result;
}

inline void undoCaptures(State& s, int player, const std::vector<CapUndo>& caps) {
    int opp = 3-player;
    for (auto& c : caps) {
        s.hash ^= ZOB_CAPS[player-1][s.caps[player]];
        s.caps[player]--;
        s.hash ^= ZOB_CAPS[player-1][s.caps[player]];
        s.board[c.x1][c.y1] = opp;
        s.board[c.x2][c.y2] = opp;
        s.hash ^= ZOB[c.x1][c.y1][opp] ^ ZOB[c.x2][c.y2][opp];
    }
}

// ── Endgame capture check ────────────────────────────────────────────────────

inline bool canBreakAlignment(const State& s, int winner, int opponent,
                               int ax, int ay) {
    const Board& b = s.board;
    for (int d=0;d<4;d++) {
        if (1 + countDir(b,ax,ay, DX[d], DY[d],winner)
              + countDir(b,ax,ay,-DX[d],-DY[d],winner) < WIN_ALIGN) continue;
        for (int x=0;x<N;x++) for (int y=0;y<N;y++) {
            if (b[x][y] != EMPTY) continue;
            State tmp = s;
            tmp.board[x][y] = opponent;
            auto caps = applyCaptures(tmp, x, y, opponent);
            if (!caps.empty() &&
                !hasAlignAt(tmp.board,ax,ay,winner) &&
                !boardHasAlign(tmp.board,winner))
                return true;
        }
        break;
    }
    return false;
}

inline bool isWin(const State& s, int x, int y, int player) {
    if (s.caps[player] >= WIN_PAIRS) return true;
    if (!hasAlignAt(s.board, x, y, player)) return false;
    return !canBreakAlignment(s, player, 3-player, x, y);
}

// ── Free-three detection ─────────────────────────────────────────────────────

inline bool isFreeThreeDir(const Board& b, int x, int y,
                            int dx, int dy, int player) {
    int opp = 3-player;
    auto cell = [&](int i) -> int {
        int nx=x+i*dx, ny=y+i*dy;
        if (!inB(nx,ny)) return -1;
        return b[nx][ny];
    };
    for (int a=-4; a<=0; a++) {
        int mine=0; bool blocked=false;
        for (int i=a; i<=a+4; i++) {
            int c=cell(i);
            if (c==-1||c==opp) { blocked=true; break; }
            if (c==player) mine++;
        }
        if (!blocked && mine==3 && cell(a-1)==EMPTY && cell(a+5)==EMPTY)
            return true;
    }
    for (int a=-5; a<=0; a++) {
        int mine=0, gaps=0; bool blocked=false;
        for (int i=a; i<=a+5; i++) {
            int c=cell(i);
            if (c==-1||c==opp) { blocked=true; break; }
            if (c==player) mine++; else gaps++;
        }
        if (!blocked && mine==3 && gaps==3
            && cell(a-1)==EMPTY && cell(a+6)==EMPTY)
            return true;
    }
    return false;
}

inline int countFreeThrees(const Board& b, int x, int y, int player) {
    int n=0;
    for (int d=0;d<4;d++)
        if (isFreeThreeDir(b,x,y,DX[d],DY[d],player)) n++;
    return n;
}

inline bool isLegal(State& s, int x, int y, int player) {
    if (!inB(x,y) || s.board[x][y]!=EMPTY) return false;
    s.hash ^= ZOB[x][y][player];
    s.board[x][y] = player;
    auto caps = applyCaptures(s,x,y,player);
    bool capMade = !caps.empty();
    int ft = capMade ? 0 : countFreeThrees(s.board,x,y,player);
    undoCaptures(s,player,caps);
    s.board[x][y] = EMPTY;
    s.hash ^= ZOB[x][y][player];
    return ft < 2;
}

// ── Evaluation ───────────────────────────────────────────────────────────────

inline int scoreWindow5(const int w[5]) {
    int score=0;
    for (int player : {BLACK,WHITE}) {
        int opp=3-player, mine=0, theirs=0;
        for (int k=0;k<5;k++) {
            if (w[k]==player) mine++;
            else if (w[k]==opp) theirs++;
        }
        if (theirs) continue;
        int pts=0;
        if      (mine==5) pts=1'000'000;
        else if (mine==4) pts=10'000;
        else if (mine==3) pts=1'000;
        else if (mine==2) pts=100;
        else if (mine==1) pts=10;
        score += (player==BLACK ? pts : -pts);
    }
    return score;
}

inline int scoreLine(const Board& b, int sx, int sy, int dx, int dy) {
    int buf[N]; int len=0;
    for (int s=0;;s++) {
        int nx=sx+s*dx, ny=sy+s*dy;
        if (!inB(nx,ny)) break;
        buf[len++] = b[nx][ny];
    }
    if (len<5) return 0;
    int sc=0;
    for (int i=0;i<=len-5;i++) sc+=scoreWindow5(buf+i);
    return sc;
}

inline int evaluate(const State& s) {
    int score = (s.caps[BLACK]-s.caps[WHITE])*4'000;
    for (int x=0;x<N;x++) score+=scoreLine(s.board,x,0, 0,1);
    for (int y=0;y<N;y++) score+=scoreLine(s.board,0,y, 1,0);
    for (int x=0;x<N;x++) score+=scoreLine(s.board,x,0, 1,1);
    for (int y=1;y<N;y++) score+=scoreLine(s.board,0,y, 1,1);
    for (int x=0;x<N;x++) score+=scoreLine(s.board,x,N-1,1,-1);
    for (int y=0;y<N-1;y++) score+=scoreLine(s.board,0,y, 1,-1);
    return score;
}

inline int quickScore(const Board& b, int x, int y, int player) {
    int sc=0;
    for (int d=0;d<4;d++) {
        int cnt = 1 + countDir(b,x,y, DX[d], DY[d],player)
                    + countDir(b,x,y,-DX[d],-DY[d],player);
        sc += (1<<cnt);
    }
    return sc;
}

// ── Candidates ───────────────────────────────────────────────────────────────

struct Move { int8_t x,y; int score; };

inline std::vector<Move> candidates(State& s, int player) {
    bool any=false;
    for (int x=0;x<N&&!any;x++)
        for (int y=0;y<N;y++) if (s.board[x][y]) { any=true; break; }
    if (!any) return {{{(int8_t)(N/2),(int8_t)(N/2),0}}};

    bool near[N][N]={};
    for (int x=0;x<N;x++) for (int y=0;y<N;y++)
        if (s.board[x][y])
            for (int dx=-CAND_RADIUS;dx<=CAND_RADIUS;dx++)
                for (int dy=-CAND_RADIUS;dy<=CAND_RADIUS;dy++) {
                    int nx=x+dx,ny=y+dy;
                    if (inB(nx,ny)) near[nx][ny]=true;
                }

    int opp=3-player;
    std::vector<Move> moves; moves.reserve(64);

    for (int x=0;x<N;x++) for (int y=0;y<N;y++) {
        if (!near[x][y]||s.board[x][y]) continue;
        if (!isLegal(s,x,y,player)) continue;
        int sc=0;
        s.hash^=ZOB[x][y][player]; s.board[x][y]=player;
        auto caps=applyCaptures(s,x,y,player);
        if (s.caps[player]>=WIN_PAIRS||hasAlignAt(s.board,x,y,player)) sc=1'000'000'000;
        else {
            s.board[x][y]=opp;
            if (hasAlignAt(s.board,x,y,opp)) sc=500'000'000;
            else {
                sc=(int)caps.size()*1'000'000;
                s.board[x][y]=player;
                sc+=quickScore(s.board,x,y,player)*100;
                s.board[x][y]=EMPTY;
            }
            s.board[x][y]=player;
        }
        undoCaptures(s,player,caps);
        s.board[x][y]=EMPTY;
        s.hash^=ZOB[x][y][player];
        moves.push_back({(int8_t)x,(int8_t)y,sc});
    }
    std::sort(moves.begin(),moves.end(),[](const Move& a,const Move& b){ return a.score>b.score; });
    if ((int)moves.size()>MAX_CANDS) moves.resize(MAX_CANDS);
    return moves;
}

// ── Transposition table ──────────────────────────────────────────────────────

enum TTFlag : uint8_t { EXACT, LOWER, UPPER };
struct TTEntry { uint64_t hash; int score; int8_t depth,bx,by; TTFlag flag; };
static constexpr int TT_BITS = 22;
static constexpr int TT_SIZE = 1<<TT_BITS;
static TTEntry g_tt[TT_SIZE];

inline void ttStore(uint64_t h,int depth,int score,TTFlag flag,int bx,int by) {
    auto& e=g_tt[h&(TT_SIZE-1)];
    if (depth>=e.depth||!e.hash)
        e={h,score,(int8_t)depth,(int8_t)bx,(int8_t)by,flag};
}
inline bool ttProbe(uint64_t h,int depth,int alpha,int beta,
                    int& score,int& bx,int& by) {
    auto& e=g_tt[h&(TT_SIZE-1)];
    if (e.hash!=h) return false;
    bx=e.bx; by=e.by;
    if (e.depth>=depth) {
        if (e.flag==EXACT){ score=e.score; return true; }
        if (e.flag==LOWER&&e.score>=beta){ score=e.score; return true; }
        if (e.flag==UPPER&&e.score<=alpha){ score=e.score; return true; }
    }
    return false;
}

// ── Minimax ──────────────────────────────────────────────────────────────────

static auto   g_searchStart = std::chrono::steady_clock::now();
static uint64_t g_nodes     = 0;

inline bool timeUp() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now()-g_searchStart).count() >= TIME_LIMIT_MS;
}

inline int minimax(State& s, int depth, int alpha, int beta,
                   bool maximising, int lx, int ly) {
    ++g_nodes;
    if (lx>=0) {
        int lp = maximising ? WHITE : BLACK;
        if (isWin(s,lx,ly,lp))
            return (lp==BLACK ? 1 : -1)*(WIN_SCORE+depth);
    }
    if (depth==0||timeUp()) return evaluate(s);

    int ttBx=-1,ttBy=-1,ttSc;
    if (ttProbe(s.hash,depth,alpha,beta,ttSc,ttBx,ttBy)) return ttSc;

    int player=maximising?BLACK:WHITE;
    auto moves=candidates(s,player);
    if (moves.empty()) return evaluate(s);
    if (ttBx>=0)
        for (int i=1;i<(int)moves.size();i++)
            if (moves[i].x==ttBx&&moves[i].y==ttBy){ std::swap(moves[0],moves[i]); break; }

    int bestSc=maximising?-INF_SCORE:INF_SCORE;
    int bestX=moves[0].x,bestY=moves[0].y,origA=alpha;

    for (auto& m : moves) {
        if (timeUp()) break;
        s.hash^=ZOB[m.x][m.y][player]; s.board[m.x][m.y]=player;
        auto caps=applyCaptures(s,m.x,m.y,player);
        int val=minimax(s,depth-1,alpha,beta,!maximising,m.x,m.y);
        undoCaptures(s,player,caps);
        s.board[m.x][m.y]=EMPTY; s.hash^=ZOB[m.x][m.y][player];
        if (maximising){ if(val>bestSc){bestSc=val;bestX=m.x;bestY=m.y;} alpha=std::max(alpha,bestSc); }
        else           { if(val<bestSc){bestSc=val;bestX=m.x;bestY=m.y;} beta=std::min(beta,bestSc); }
        if (beta<=alpha) break;
    }
    TTFlag flag=(bestSc<=origA)?UPPER:(bestSc>=beta?LOWER:EXACT);
    ttStore(s.hash,depth,bestSc,flag,bestX,bestY);
    return bestSc;
}

// ── Iterative deepening ──────────────────────────────────────────────────────

struct AIResult {
    int x, y;
    int depth_reached;
    int score;
    long ms;
};

inline AIResult findBestMove(State& s, int aiPlayer) {
    g_searchStart=std::chrono::steady_clock::now();
    g_nodes=0;

    auto moves=candidates(s,aiPlayer);
    assert(!moves.empty());

    int bx=moves[0].x, by=moves[0].y;
    int finalScore=0, finalDepth=1;

    for (int d=1; d<=MAX_DEPTH; d++) {
        if (timeUp()) break;
        int alpha=-INF_SCORE,beta=INF_SCORE;
        int ibx=moves[0].x,iby=moves[0].y,bestSc=(aiPlayer==BLACK)?-INF_SCORE:INF_SCORE;

        for (auto& m : moves) {
            if (timeUp()) break;
            s.hash^=ZOB[m.x][m.y][aiPlayer]; s.board[m.x][m.y]=aiPlayer;
            auto caps=applyCaptures(s,m.x,m.y,aiPlayer);
            int val=minimax(s,d-1,alpha,beta,aiPlayer!=BLACK,m.x,m.y);
            undoCaptures(s,aiPlayer,caps);
            s.board[m.x][m.y]=EMPTY; s.hash^=ZOB[m.x][m.y][aiPlayer];
            bool better=(aiPlayer==BLACK)?val>bestSc:val<bestSc;
            if (better){ bestSc=val; ibx=m.x; iby=m.y; }
            if (aiPlayer==BLACK) alpha=std::max(alpha,val);
            else                 beta=std::min(beta,val);
        }
        if (!timeUp()){ bx=ibx; by=iby; finalScore=bestSc; finalDepth=d; }
        if (std::abs(finalScore)>=WIN_SCORE/2) break;
    }
    auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now()-g_searchStart).count();
    return {bx,by,finalDepth,finalScore,(long)ms};
}