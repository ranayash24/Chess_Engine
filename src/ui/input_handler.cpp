#include "input_handler.h"
#include "game/move_generator.h"
#include "constants.h"

ClickResult handle_click(int mx, int my,
                         Board& board,
                         std::optional<std::pair<int,int>> sel,
                         int turn) {
    int bx  = mx - BOARD_OFFSET_X;   // x relative to board left edge
    if (bx < 0) return {};            // clicked on the eval bar
    int col = bx / SQUARE_SIZE;
    int row = my / SQUARE_SIZE;
    if (row<0||row>=8||col<0||col>=8) return {};

    int8_t clicked = board.get_piece(row, col);
    ClickResult result;

    if (sel.has_value()) {
        auto [fr, fc] = *sel;

        // Same square — deselect
        if (row==fr && col==fc) {
            result.selected = std::nullopt;
            return result;
        }

        // Another friendly piece — switch selection
        if (clicked != EMPTY && piece_color(clicked) == turn) {
            result.selected = {{row, col}};
            return result;
        }

        // Attempt the move
        auto legal = get_legal_moves(board, fr, fc);
        bool is_legal = false;
        for (auto [lr,lc] : legal)
            if (lr==row && lc==col) { is_legal=true; break; }

        if (is_legal) {
            int8_t piece = board.get_piece(fr, fc);
            int promo_row = (turn==WHITE) ? 0 : 7;
            if (piece_type(piece)==PT_PAWN && row==promo_row) {
                result.promotion_pending = Move{(int8_t)fr,(int8_t)fc,(int8_t)row,(int8_t)col};
                result.selected = std::nullopt;
                return result;
            }
            Move m = {(int8_t)fr,(int8_t)fc,(int8_t)row,(int8_t)col};
            board.apply_move(m);
            result.turn_changed = true;
            result.last_move    = m;
            result.selected     = std::nullopt;
            return result;
        }

        // Illegal — deselect
        result.selected = std::nullopt;
        return result;
    }

    // No selection yet: select if friendly piece
    if (clicked != EMPTY && piece_color(clicked) == turn)
        result.selected = {{row, col}};
    return result;
}
