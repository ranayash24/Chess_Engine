#include "board.h"
#include <cstdlib>
#include <cstring>

void Board::init() {
    memset(grid, 0, sizeof(grid));

    // Row 0: black back rank
    grid[0][0]=B_ROOK; grid[0][1]=B_KNIGHT; grid[0][2]=B_BISHOP;
    grid[0][3]=B_QUEEN; grid[0][4]=B_KING; grid[0][5]=B_BISHOP;
    grid[0][6]=B_KNIGHT; grid[0][7]=B_ROOK;
    for (int c=0;c<8;c++) grid[1][c] = B_PAWN;

    // Row 6-7: white
    for (int c=0;c<8;c++) grid[6][c] = W_PAWN;
    grid[7][0]=W_ROOK; grid[7][1]=W_KNIGHT; grid[7][2]=W_BISHOP;
    grid[7][3]=W_QUEEN; grid[7][4]=W_KING; grid[7][5]=W_BISHOP;
    grid[7][6]=W_KNIGHT; grid[7][7]=W_ROOK;

    white_king_moved = black_king_moved = false;
    wrm_left = wrm_right = brm_left = brm_right = false;
    ep_row = ep_col = -1;
}

int8_t Board::get_piece(int r, int c) const {
    if (r<0||r>=8||c<0||c>=8) return EMPTY;
    return grid[r][c];
}

void Board::move_piece(int fr, int fc, int tr, int tc) {
    grid[tr][tc] = grid[fr][fc];
    grid[fr][fc] = EMPTY;
}

// ── apply_move ────────────────────────────────────────────────────────────────

void Board::apply_move(Move m, int8_t promotion_piece) {
    int8_t piece = grid[m.fr][m.fc];
    int    color = piece_color(piece);
    int    kind  = piece_type(piece);
    int8_t new_ep_row = -1, new_ep_col = -1;

    // Castling: also slide the rook
    if (kind == PT_KING && abs(m.tc - m.fc) == 2) {
        if (m.tc > m.fc) move_piece(m.fr, 7, m.fr, m.tc-1);
        else             move_piece(m.fr, 0, m.fr, m.tc+1);
    }

    // En passant: remove captured pawn sitting beside us
    if (kind == PT_PAWN && m.tc != m.fc && grid[m.tr][m.tc] == EMPTY)
        grid[m.fr][m.tc] = EMPTY;

    move_piece(m.fr, m.fc, m.tr, m.tc);

    if (kind == PT_PAWN) {
        if (abs(m.tr - m.fr) == 2) { new_ep_row = m.tr; new_ep_col = m.tc; }
        int promo = (color==WHITE) ? 0 : 7;
        if (m.tr == promo)
            grid[m.tr][m.tc] = (color==WHITE) ? promotion_piece : -promotion_piece;
    }

    if (kind == PT_KING) {
        if (color==WHITE) white_king_moved=true; else black_king_moved=true;
    }
    if (kind == PT_ROOK) {
        auto& l = (color==WHITE) ? wrm_left  : brm_left;
        auto& r = (color==WHITE) ? wrm_right : brm_right;
        if (m.fc==0) l=true;
        if (m.fc==7) r=true;
    }

    ep_row = new_ep_row;
    ep_col = new_ep_col;
}

// ── make_move / undo_move (search) ────────────────────────────────────────────

UndoInfo Board::make_move(Move m) {
    UndoInfo u;
    u.from_piece   = grid[m.fr][m.fc];
    u.captured     = grid[m.tr][m.tc];
    u.prev_ep_row  = ep_row;
    u.prev_ep_col  = ep_col;
    u.prev_wkm     = white_king_moved;
    u.prev_bkm     = black_king_moved;
    u.prev_wrl     = wrm_left;  u.prev_wrr = wrm_right;
    u.prev_brl     = brm_left;  u.prev_brr = brm_right;
    u.did_ep       = false;
    u.did_castle   = false;
    u.ep_cap_row   = -1; u.ep_cap_col = -1; u.ep_cap_piece = EMPTY;

    int8_t piece = grid[m.fr][m.fc];
    int    color = piece_color(piece);
    int    kind  = piece_type(piece);
    int8_t new_ep_row = -1, new_ep_col = -1;

    // Castling
    if (kind == PT_KING && abs(m.tc - m.fc) == 2) {
        u.did_castle = true;
        if (m.tc > m.fc) { u.rook_fr=m.fr; u.rook_fc=7; u.rook_tr=m.fr; u.rook_tc=m.tc-1; }
        else             { u.rook_fr=m.fr; u.rook_fc=0; u.rook_tr=m.fr; u.rook_tc=m.tc+1; }
        move_piece(u.rook_fr, u.rook_fc, u.rook_tr, u.rook_tc);
    }

    // En passant
    if (kind == PT_PAWN) {
        if (m.tc != m.fc && grid[m.tr][m.tc] == EMPTY) {
            u.did_ep       = true;
            u.ep_cap_row   = m.fr;
            u.ep_cap_col   = m.tc;
            u.ep_cap_piece = grid[m.fr][m.tc];
            grid[m.fr][m.tc] = EMPTY;
        }
        if (abs(m.tr - m.fr) == 2) { new_ep_row = m.tr; new_ep_col = m.tc; }
    }

    move_piece(m.fr, m.fc, m.tr, m.tc);

    // Auto-promote to queen (sufficient for search)
    if (kind == PT_PAWN) {
        int promo = (color==WHITE) ? 0 : 7;
        if (m.tr == promo)
            grid[m.tr][m.tc] = (color==WHITE) ? W_QUEEN : B_QUEEN;
    }

    if (kind == PT_KING) {
        if (color==WHITE) white_king_moved=true; else black_king_moved=true;
    }
    if (kind == PT_ROOK) {
        auto& l = (color==WHITE) ? wrm_left  : brm_left;
        auto& r = (color==WHITE) ? wrm_right : brm_right;
        if (m.fc==0) l=true;
        if (m.fc==7) r=true;
    }

    ep_row = new_ep_row;
    ep_col = new_ep_col;
    return u;
}

void Board::undo_move(Move m, const UndoInfo& u) {
    grid[m.fr][m.fc] = u.from_piece;
    grid[m.tr][m.tc] = u.captured;

    if (u.did_ep)
        grid[u.ep_cap_row][u.ep_cap_col] = u.ep_cap_piece;

    if (u.did_castle) {
        grid[u.rook_fr][u.rook_fc] = grid[u.rook_tr][u.rook_tc];
        grid[u.rook_tr][u.rook_tc] = EMPTY;
    }

    ep_row          = u.prev_ep_row;
    ep_col          = u.prev_ep_col;
    white_king_moved = u.prev_wkm;
    black_king_moved = u.prev_bkm;
    wrm_left         = u.prev_wrl;  wrm_right = u.prev_wrr;
    brm_left         = u.prev_brl;  brm_right = u.prev_brr;
}
