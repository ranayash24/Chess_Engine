#pragma once
#include "constants.h"

// ── Move ──────────────────────────────────────────────────────────────────────

struct Move {
    int8_t fr, fc, tr, tc;
    bool operator==(const Move& o) const {
        return fr==o.fr && fc==o.fc && tr==o.tr && tc==o.tc;
    }
    bool valid() const { return fr >= 0; }
};

inline constexpr Move NULL_MOVE = {-1, -1, -1, -1};

// ── Undo bundle (for search make/undo) ────────────────────────────────────────

struct UndoInfo {
    int8_t from_piece;
    int8_t captured;
    int8_t prev_ep_row, prev_ep_col;
    bool prev_wkm, prev_bkm;
    bool prev_wrl, prev_wrr;
    bool prev_brl, prev_brr;
    // en passant capture info
    bool   did_ep;
    int8_t ep_cap_row, ep_cap_col;
    int8_t ep_cap_piece;
    // castling rook info
    bool   did_castle;
    int8_t rook_fr, rook_fc, rook_tr, rook_tc;
};

// ── Board ─────────────────────────────────────────────────────────────────────

struct Board {
    int8_t grid[8][8];

    // Castling rights
    bool white_king_moved;
    bool black_king_moved;
    bool wrm_left,  wrm_right;   // white rook moved
    bool brm_left,  brm_right;   // black rook moved

    // En-passant target: position of the pawn that just moved 2 squares
    // (-1,-1) when no EP is possible
    int8_t ep_row, ep_col;

    void   init();
    int8_t get_piece(int r, int c) const;
    void   move_piece(int fr, int fc, int tr, int tc);

    // Full game move (includes promotion choice, updates all flags)
    void apply_move(Move m, int8_t promotion_piece = W_QUEEN);

    // Search helpers — matched make/undo pair, auto-promotes to queen
    UndoInfo make_move(Move m);
    void     undo_move(Move m, const UndoInfo& u);
};
