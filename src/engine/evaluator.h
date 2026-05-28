#pragma once
#include "game/board.h"

// Returns score from White's perspective:
//   positive → White better, negative → Black better
int evaluate(const Board& board);
