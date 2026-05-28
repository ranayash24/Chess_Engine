#pragma once
#include "game/board.h"
#include <vector>
#include <utility>
#include <optional>

struct ClickResult {
    std::optional<std::pair<int,int>> selected;
    std::optional<Move>               promotion_pending;
    bool                              turn_changed = false;
    Move                              last_move    = NULL_MOVE;
};

ClickResult handle_click(int mx, int my,
                         Board& board,
                         std::optional<std::pair<int,int>> selected,
                         int turn);
