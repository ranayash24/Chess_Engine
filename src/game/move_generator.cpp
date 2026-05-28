#include "move_generator.h"
#include <algorithm>

// ── Sliding / jumping helpers ──────────────────────────────────────────────────

static std::vector<Square> slide(const Board& b, int row, int col, int color,
                                  const int (*dirs)[2], int n) {
    std::vector<Square> m;
    for (int d = 0; d < n; ++d) {
        int r = row + dirs[d][0], c = col + dirs[d][1];
        while (r>=0&&r<8&&c>=0&&c<8) {
            int8_t t = b.grid[r][c];
            if (t == EMPTY) {
                m.push_back({r,c});
            } else {
                if (piece_color(t) != color) m.push_back({r,c});
                break;
            }
            r += dirs[d][0]; c += dirs[d][1];
        }
    }
    return m;
}

static std::vector<Square> jump(const Board& b, int row, int col, int color,
                                 const int (*offs)[2], int n) {
    std::vector<Square> m;
    for (int i=0; i<n; ++i) {
        int r = row+offs[i][0], c = col+offs[i][1];
        if (r<0||r>=8||c<0||c>=8) continue;
        int8_t t = b.grid[r][c];
        if (t==EMPTY || piece_color(t)!=color) m.push_back({r,c});
    }
    return m;
}

// ── Per-piece raw-move generators ─────────────────────────────────────────────

static std::vector<Square> pawn_moves(const Board& b, int row, int col, int color) {
    std::vector<Square> m;
    int dir = (color==WHITE) ? -1 : 1;
    int start = (color==WHITE) ? 6 : 1;

    // Forward 1
    int r1 = row+dir;
    if (r1>=0&&r1<8 && b.grid[r1][col]==EMPTY) {
        m.push_back({r1,col});
        int r2 = row+2*dir;
        if (row==start && r2>=0&&r2<8 && b.grid[r2][col]==EMPTY)
            m.push_back({r2,col});
    }
    // Diagonal captures + en passant
    for (int dc : {-1,1}) {
        int tr = row+dir, tc = col+dc;
        if (tr<0||tr>=8||tc<0||tc>=8) continue;
        int8_t t = b.grid[tr][tc];
        if (t!=EMPTY && piece_color(t)!=color) {
            m.push_back({tr,tc});
        } else if (b.ep_row==row && b.ep_col==tc) {
            // EP: enemy pawn sits at (row,tc), we land at (tr,tc)
            m.push_back({tr,tc});
        }
    }
    return m;
}

static std::vector<Square> rook_moves(const Board& b, int row, int col, int color) {
    static const int d[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
    return slide(b, row, col, color, d, 4);
}
static std::vector<Square> bishop_moves(const Board& b, int row, int col, int color) {
    static const int d[4][2] = {{-1,-1},{-1,1},{1,-1},{1,1}};
    return slide(b, row, col, color, d, 4);
}
static std::vector<Square> queen_moves(const Board& b, int row, int col, int color) {
    static const int d[8][2] = {{-1,0},{1,0},{0,-1},{0,1},{-1,-1},{-1,1},{1,-1},{1,1}};
    return slide(b, row, col, color, d, 8);
}
static std::vector<Square> knight_moves(const Board& b, int row, int col, int color) {
    static const int o[8][2] = {{-2,-1},{-2,1},{-1,-2},{-1,2},{1,-2},{1,2},{2,-1},{2,1}};
    return jump(b, row, col, color, o, 8);
}
static std::vector<Square> king_basic(const Board& b, int row, int col, int color) {
    static const int o[8][2] = {{-1,-1},{-1,0},{-1,1},{0,-1},{0,1},{1,-1},{1,0},{1,1}};
    return jump(b, row, col, color, o, 8);
}

// Raw moves with no castling — used inside is_in_check to break recursion
static std::vector<Square> raw_no_castle(const Board& b, int row, int col) {
    int8_t p = b.grid[row][col];
    if (p==EMPTY) return {};
    int color = piece_color(p);
    switch (piece_type(p)) {
        case PT_PAWN:   return pawn_moves  (b, row, col, color);
        case PT_KNIGHT: return knight_moves(b, row, col, color);
        case PT_BISHOP: return bishop_moves(b, row, col, color);
        case PT_ROOK:   return rook_moves  (b, row, col, color);
        case PT_QUEEN:  return queen_moves (b, row, col, color);
        case PT_KING:   return king_basic  (b, row, col, color);
        default: return {};
    }
}

// ── Check detection ────────────────────────────────────────────────────────────

bool is_square_attacked(const Board& b, int row, int col, int by_color) {
    for (int r=0;r<8;r++) for (int c=0;c<8;c++) {
        int8_t p = b.grid[r][c];
        if (p==EMPTY || piece_color(p)!=by_color) continue;
        for (auto [mr,mc] : raw_no_castle(b, r, c))
            if (mr==row && mc==col) return true;
    }
    return false;
}

bool is_in_check(const Board& b, int color) {
    int8_t king = (color==WHITE) ? W_KING : B_KING;
    for (int r=0;r<8;r++) for (int c=0;c<8;c++)
        if (b.grid[r][c]==king)
            return is_square_attacked(b, r, c, -color);
    return false;
}

// ── King moves with castling ───────────────────────────────────────────────────

static std::vector<Square> king_moves_full(const Board& b, int row, int col, int color) {
    auto moves = king_basic(b, row, col, color);

    bool km = (color==WHITE) ? b.white_king_moved : b.black_king_moved;
    if (km || is_in_check(b, color)) return moves;

    int8_t rook  = (color==WHITE) ? W_ROOK : B_ROOK;
    bool rl = (color==WHITE) ? b.wrm_left  : b.brm_left;
    bool rr = (color==WHITE) ? b.wrm_right : b.brm_right;
    int  en = -color;

    // Kingside
    if (!rr && b.grid[row][7]==rook &&
        b.grid[row][col+1]==EMPTY && b.grid[row][col+2]==EMPTY &&
        !is_square_attacked(b,row,col+1,en) && !is_square_attacked(b,row,col+2,en))
        moves.push_back({row, col+2});

    // Queenside
    if (!rl && b.grid[row][0]==rook &&
        b.grid[row][col-1]==EMPTY && b.grid[row][col-2]==EMPTY && b.grid[row][col-3]==EMPTY &&
        !is_square_attacked(b,row,col-1,en) && !is_square_attacked(b,row,col-2,en))
        moves.push_back({row, col-2});

    return moves;
}

// ── Check filtering ────────────────────────────────────────────────────────────

static std::vector<Square> filter_check(Board b, int row, int col,
                                         const std::vector<Square>& raw) {
    int8_t piece = b.grid[row][col];
    int color = piece_color(piece);
    int kind  = piece_type(piece);
    std::vector<Square> safe;

    for (auto [tr,tc] : raw) {
        int8_t cap = b.grid[tr][tc];

        // Temporarily move the castling rook
        int rk_fr=-1,rk_fc=-1,rk_tr=-1,rk_tc=-1;
        if (kind==PT_KING && abs(tc-col)==2) {
            if (tc>col) { rk_fr=row;rk_fc=7;rk_tr=row;rk_tc=tc-1; }
            else        { rk_fr=row;rk_fc=0;rk_tr=row;rk_tc=tc+1; }
            b.move_piece(rk_fr,rk_fc,rk_tr,rk_tc);
        }
        // Temporarily remove en-passant captured pawn
        int ep_r=-1,ep_c=-1; int8_t ep_p=EMPTY;
        if (kind==PT_PAWN && tc!=col && cap==EMPTY) {
            ep_r=row; ep_c=tc;
            ep_p = b.grid[row][tc];
            b.grid[row][tc] = EMPTY;
        }

        b.move_piece(row,col,tr,tc);
        if (!is_in_check(b, color)) safe.push_back({tr,tc});

        // Undo
        b.move_piece(tr,tc,row,col);
        b.grid[tr][tc] = cap;
        if (ep_r>=0) b.grid[ep_r][ep_c] = ep_p;
        if (rk_fr>=0) b.move_piece(rk_tr,rk_tc,rk_fr,rk_fc);
    }
    return safe;
}

// ── Public API ─────────────────────────────────────────────────────────────────

std::vector<Square> get_legal_moves(const Board& board, int row, int col) {
    int8_t p = board.get_piece(row,col);
    if (p==EMPTY) return {};
    int color = piece_color(p);
    int kind  = piece_type(p);

    std::vector<Square> raw;
    switch (kind) {
        case PT_PAWN:   raw = pawn_moves  (board,row,col,color); break;
        case PT_KNIGHT: raw = knight_moves(board,row,col,color); break;
        case PT_BISHOP: raw = bishop_moves(board,row,col,color); break;
        case PT_ROOK:   raw = rook_moves  (board,row,col,color); break;
        case PT_QUEEN:  raw = queen_moves (board,row,col,color); break;
        case PT_KING:   raw = king_moves_full(board,row,col,color); break;
        default: return {};
    }
    return filter_check(board, row, col, raw);
}

MoveList get_all_raw_moves(const Board& board, int color) {
    MoveList moves;
    for (int r=0;r<8;r++) for (int c=0;c<8;c++) {
        int8_t p = board.grid[r][c];
        if (p==EMPTY || piece_color(p)!=color) continue;
        for (auto [tr,tc] : raw_no_castle(board,r,c))
            moves.push_back({(int8_t)r,(int8_t)c,(int8_t)tr,(int8_t)tc});
    }
    return moves;
}

static bool has_legal_moves(Board b, int color) {
    for (int r=0;r<8;r++) for (int c=0;c<8;c++) {
        int8_t p = b.grid[r][c];
        if (p==EMPTY || piece_color(p)!=color) continue;
        if (!get_legal_moves(b,r,c).empty()) return true;
    }
    return false;
}

bool is_checkmate(const Board& b, int color) {
    return is_in_check(b,color) && !has_legal_moves(b,color);
}
bool is_stalemate(const Board& b, int color) {
    return !is_in_check(b,color) && !has_legal_moves(b,color);
}
