#pragma once
#include "game/board.h"

// Returns the best move for `color` (WHITE=1 / BLACK=-1) at `depth` ply.
// Returns NULL_MOVE if the position is terminal (no moves).
Move get_best_move(Board board, int color, int depth = 3);
