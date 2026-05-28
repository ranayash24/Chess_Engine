#pragma once
#include "board.h"
#include <vector>
#include <utility>

using Square   = std::pair<int,int>;
using MoveList = std::vector<Move>;

// Legal moves for one square (check-filtered) — used by the UI
std::vector<Square> get_legal_moves(const Board& board, int row, int col);

// All raw moves for a color — no check filtering, no castling (fast, for search)
MoveList get_all_raw_moves(const Board& board, int color);

// Check / terminal-state queries
bool is_in_check   (const Board& board, int color);
bool is_checkmate  (const Board& board, int color);
bool is_stalemate  (const Board& board, int color);
bool is_square_attacked(const Board& board, int row, int col, int by_color);
