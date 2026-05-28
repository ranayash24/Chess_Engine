#pragma once
#include <cstdint>

// Window / board geometry
inline constexpr int ROWS           = 8;
inline constexpr int COLS           = 8;
inline constexpr int SQUARE_SIZE    = 100;
inline constexpr int EVAL_BAR_W     = 20;
inline constexpr int BOARD_OFFSET_X = EVAL_BAR_W;
inline constexpr int WIDTH          = SQUARE_SIZE * COLS + EVAL_BAR_W;  // 820
inline constexpr int HEIGHT         = SQUARE_SIZE * ROWS;                // 800
inline constexpr int FPS            = 60;

// Piece values (centipawns)
inline constexpr int PAWN_VALUE   = 100;
inline constexpr int KNIGHT_VALUE = 300;
inline constexpr int BISHOP_VALUE = 300;
inline constexpr int ROOK_VALUE   = 500;
inline constexpr int QUEEN_VALUE  = 900;
inline constexpr int KING_VALUE   = 20000;

// Piece encoding:
//   0 = empty
//   positive = white  (1=P 2=N 3=B 4=R 5=Q 6=K)
//   negative = black  (-1=p -2=n -3=b -4=r -5=q -6=k)
inline constexpr int8_t EMPTY    = 0;
inline constexpr int8_t W_PAWN   = 1;
inline constexpr int8_t W_KNIGHT = 2;
inline constexpr int8_t W_BISHOP = 3;
inline constexpr int8_t W_ROOK   = 4;
inline constexpr int8_t W_QUEEN  = 5;
inline constexpr int8_t W_KING   = 6;
inline constexpr int8_t B_PAWN   = -1;
inline constexpr int8_t B_KNIGHT = -2;
inline constexpr int8_t B_BISHOP = -3;
inline constexpr int8_t B_ROOK   = -4;
inline constexpr int8_t B_QUEEN  = -5;
inline constexpr int8_t B_KING   = -6;

// Piece-type indices (abs of piece encoding)
inline constexpr int PT_PAWN   = 1;
inline constexpr int PT_KNIGHT = 2;
inline constexpr int PT_BISHOP = 3;
inline constexpr int PT_ROOK   = 4;
inline constexpr int PT_QUEEN  = 5;
inline constexpr int PT_KING   = 6;

// Color sentinels
inline constexpr int WHITE = 1;
inline constexpr int BLACK = -1;

// ── Piece helpers ──────────────────────────────────────────────────────────────
inline int  piece_color(int8_t p) { return (p > 0) ? WHITE : ((p < 0) ? BLACK : 0); }
inline int  piece_type (int8_t p) { return p > 0 ? (int)p : -(int)p; }
inline bool is_empty   (int8_t p) { return p == 0; }
