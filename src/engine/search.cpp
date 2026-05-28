#include "search.h"
#include "evaluator.h"
#include "game/move_generator.h"
#include "constants.h"

#include <algorithm>
#include <chrono>
#include <climits>
#include <cstring>
#include <random>
#include <string>
#include <unordered_map>

// ── Constants ─────────────────────────────────────────────────────────────────

static constexpr int CHECKMATE_SCORE = 100'000;
static constexpr double TIME_LIMIT   = 1.0;
static constexpr int TT_EXACT = 0, TT_LOWER = 1, TT_UPPER = 2;

// ── Timing ────────────────────────────────────────────────────────────────────

using Clock = std::chrono::steady_clock;
using TP    = Clock::time_point;

static inline double elapsed(const TP& start) {
    return std::chrono::duration<double>(Clock::now() - start).count();
}

// ── Transposition table ───────────────────────────────────────────────────────

struct TTEntry { int score; int8_t depth; uint8_t flag; };

static std::unordered_map<std::string, TTEntry> s_tt;
static constexpr int TT_MAX = 500'000;

static std::string board_key(const Board& b, int depth, bool maximizing) {
    char buf[74];
    for (int i=0;i<64;i++) buf[i] = (char)(b.grid[i/8][i%8] + 7);
    buf[64]=(char)b.white_king_moved; buf[65]=(char)b.black_king_moved;
    buf[66]=(char)b.wrm_left;  buf[67]=(char)b.wrm_right;
    buf[68]=(char)b.brm_left;  buf[69]=(char)b.brm_right;
    buf[70]=(char)(b.ep_row+1); buf[71]=(char)(b.ep_col+1);
    buf[72]=(char)depth; buf[73]=(char)maximizing;
    return {buf, 74};
}

// ── MVV-LVA move ordering ─────────────────────────────────────────────────────

static const int ORDER_VAL[7] = {0, 1, 3, 3, 5, 9, 0};

static int capture_key(const Board& b, Move m) {
    int8_t t = b.grid[m.tr][m.tc];
    if (t == EMPTY) return 0;           // quiet move
    int victim   = ORDER_VAL[piece_type(t)];
    int attacker = ORDER_VAL[piece_type(b.grid[m.fr][m.fc])];
    return -(victim * 10 - attacker);   // lower = better capture (ascending sort)
}

// ── Quiescence search ─────────────────────────────────────────────────────────

static int quiescence(Board& b, int alpha, int beta, bool maximizing, const TP& t0) {
    if (elapsed(t0) > TIME_LIMIT) return evaluate(b);

    int stand = evaluate(b);
    if (maximizing) {
        if (stand >= beta)  return beta;
        if (stand > alpha)  alpha = stand;
    } else {
        if (stand <= alpha) return alpha;
        if (stand < beta)   beta  = stand;
    }

    int color = maximizing ? WHITE : BLACK;
    auto all  = get_all_raw_moves(b, color);

    // Keep only captures
    all.erase(std::remove_if(all.begin(), all.end(),
        [&](Move m){ return b.grid[m.tr][m.tc] == EMPTY; }), all.end());
    std::sort(all.begin(), all.end(),
        [&](Move a, Move bm){ return capture_key(b,a) < capture_key(b,bm); });

    for (auto m : all) {
        auto u = b.make_move(m);
        int score = quiescence(b, alpha, beta, !maximizing, t0);
        b.undo_move(m, u);

        if (maximizing) {
            if (score > alpha) alpha = score;
            if (alpha >= beta) return beta;
        } else {
            if (score < beta)  beta  = score;
            if (alpha >= beta) return alpha;
        }
    }
    return maximizing ? alpha : beta;
}

// ── Minimax with alpha-beta + TT ──────────────────────────────────────────────

static int minimax(Board& b, int depth, int alpha, int beta,
                   bool maximizing, const TP& t0) {
    if (elapsed(t0) > TIME_LIMIT) return evaluate(b);

    int orig_alpha = alpha;
    int color = maximizing ? WHITE : BLACK;

    // TT lookup
    auto key = board_key(b, depth, maximizing);
    auto it  = s_tt.find(key);
    if (it != s_tt.end()) {
        const auto& e = it->second;
        if (e.flag == TT_EXACT) return e.score;
        if (e.flag == TT_LOWER) alpha = std::max(alpha, (int)e.score);
        else                    beta  = std::min(beta,  (int)e.score);
        if (alpha >= beta) return e.score;
    }

    if (depth == 0)
        return quiescence(b, alpha, beta, maximizing, t0);

    auto moves = get_all_raw_moves(b, color);
    if (moves.empty()) {
        if (is_in_check(b, color))
            return maximizing ? -CHECKMATE_SCORE : CHECKMATE_SCORE;
        return 0;  // stalemate
    }
    std::sort(moves.begin(), moves.end(),
        [&](Move a, Move bm){ return capture_key(b,a) < capture_key(b,bm); });

    int best;
    if (maximizing) {
        best = INT_MIN;
        for (auto m : moves) {
            auto u = b.make_move(m);
            int s  = minimax(b, depth-1, alpha, beta, false, t0);
            b.undo_move(m, u);
            if (s > best) best = s;
            if (best > alpha) alpha = best;
            if (beta <= alpha) break;
        }
    } else {
        best = INT_MAX;
        for (auto m : moves) {
            auto u = b.make_move(m);
            int s  = minimax(b, depth-1, alpha, beta, true, t0);
            b.undo_move(m, u);
            if (s < best) best = s;
            if (best < beta) beta = best;
            if (beta <= alpha) break;
        }
    }

    // Store in TT
    if (elapsed(t0) <= TIME_LIMIT && (int)s_tt.size() < TT_MAX) {
        TTEntry e;
        e.score = best;
        e.depth = (int8_t)depth;
        if      (best >= beta)       e.flag = TT_LOWER;
        else if (best <= orig_alpha) e.flag = TT_UPPER;
        else                         e.flag = TT_EXACT;
        s_tt[key] = e;
    }
    return best;
}

// ── Public API ─────────────────────────────────────────────────────────────────

Move get_best_move(Board board, int color, int depth) {
    if ((int)s_tt.size() > TT_MAX) s_tt.clear();

    bool maximizing = (color == WHITE);
    Move best_move  = NULL_MOVE;
    auto t0         = Clock::now();

    // Piece-count adaptive depth
    int pieces = 0;
    for (int r=0;r<8;r++) for (int c=0;c<8;c++)
        if (board.grid[r][c] != EMPTY) pieces++;
    int actual_depth = (pieces > 20) ? std::min(depth, 2) : depth;

    // Iterative deepening: d=1 → d=2 → … → d=actual_depth
    for (int d = 1; d <= actual_depth; ++d) {
        if (elapsed(t0) > TIME_LIMIT) break;

        Move   candidate  = NULL_MOVE;
        int    best_score = maximizing ? INT_MIN : INT_MAX;
        auto   moves      = get_all_raw_moves(board, color);
        std::sort(moves.begin(), moves.end(),
            [&](Move a, Move b){ return capture_key(board,a) < capture_key(board,b); });

        for (auto m : moves) {
            if (elapsed(t0) > TIME_LIMIT) break;

            auto u = board.make_move(m);
            int  s = minimax(board, d-1, INT_MIN/2, INT_MAX/2, !maximizing, t0);
            board.undo_move(m, u);

            if (maximizing ? (s > best_score) : (s < best_score)) {
                best_score = s;
                candidate  = m;
            }
        }

        // Only commit a fully completed depth
        if (candidate.valid() && elapsed(t0) <= TIME_LIMIT)
            best_move = candidate;
    }
    return best_move;
}
