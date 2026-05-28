#include "renderer.h"
#include "constants.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

// ── Colors ────────────────────────────────────────────────────────────────────
static const SDL_Color C_WHITE_SQ  = {240,217,181,255};
static const SDL_Color C_BLACK_SQ  = {181,136, 99,255};
static const SDL_Color C_HIGHLIGHT = {130,151,105,255};
static const SDL_Color C_LEGAL     = {100,100,100,180};
static const SDL_Color C_DANGER    = {200, 30, 30,255};
static const SDL_Color C_BG        = { 49, 46, 43,255};

static const SDL_Color C_BTN_NORMAL    = { 70, 65, 60,255};
static const SDL_Color C_BTN_BORDER    = {100, 95, 90,255};
static const SDL_Color C_GOLD          = {255,200, 50,255};
static const SDL_Color C_TEXT_WHITE    = {240,240,240,255};
static const SDL_Color C_TEXT_DARK     = { 40, 40, 40,255};
static const SDL_Color C_LAST_MV_LIGHT = {247,247,105,255};  // chess.com yellow (light sq)
static const SDL_Color C_LAST_MV_DARK  = {187,203, 43,255};  // chess.com yellow (dark sq)

// ── Fonts ─────────────────────────────────────────────────────────────────────
static TTF_Font* s_font_sm = nullptr;  // 16pt — coordinates
static TTF_Font* s_font_md = nullptr;  // 24pt — menu buttons
static TTF_Font* s_font_lg = nullptr;  // 52pt — end screen / title

static void load_font() {
    const char* paths[] = {
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/Library/Fonts/Arial.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/truetype/freefont/FreeSans.ttf",
        nullptr
    };
    for (int i = 0; paths[i]; ++i) {
        s_font_sm = TTF_OpenFont(paths[i], 16);
        if (s_font_sm) {
            s_font_md = TTF_OpenFont(paths[i], 24);
            s_font_lg = TTF_OpenFont(paths[i], 52);
            return;
        }
    }
}

void renderer_init(SDL_Renderer*) { load_font(); }
void renderer_quit() {
    if (s_font_sm) { TTF_CloseFont(s_font_sm); s_font_sm = nullptr; }
    if (s_font_md) { TTF_CloseFont(s_font_md); s_font_md = nullptr; }
    if (s_font_lg) { TTF_CloseFont(s_font_lg); s_font_lg = nullptr; }
}

// ── Asset loading ─────────────────────────────────────────────────────────────

PieceImages load_pieces(SDL_Renderer* ren, const std::string& dir) {
    PieceImages out;
    const struct { int val; const char* name; } defs[] = {
        { W_PAWN,  "wP"}, { W_KNIGHT,"wN"}, { W_BISHOP,"wB"},
        { W_ROOK,  "wR"}, { W_QUEEN, "wQ"}, { W_KING,  "wK"},
        { B_PAWN,  "bP"}, { B_KNIGHT,"bN"}, { B_BISHOP,"bB"},
        { B_ROOK,  "bR"}, { B_QUEEN, "bQ"}, { B_KING,  "bK"},
    };
    for (auto& d : defs) {
        std::string path = dir + "/" + d.name + ".png";
        SDL_Texture* tex = IMG_LoadTexture(ren, path.c_str());
        if (tex) out[d.val] = tex;
        else     SDL_Log("Missing piece image: %s", path.c_str());
    }
    return out;
}

// ── Helpers ───────────────────────────────────────────────────────────────────

static void set_color(SDL_Renderer* ren, SDL_Color c) {
    SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, c.a);
}

static void fill_circle(SDL_Renderer* ren, int cx, int cy, int r) {
    for (int dy = -r; dy <= r; ++dy) {
        int dx = (int)sqrt((double)(r*r - dy*dy));
        SDL_RenderDrawLine(ren, cx-dx, cy+dy, cx+dx, cy+dy);
    }
}

static void draw_text_centered(SDL_Renderer* ren, TTF_Font* font,
                                const std::string& text, SDL_Color col,
                                int cx, int cy) {
    if (!font) return;
    SDL_Surface* surf = TTF_RenderText_Blended(font, text.c_str(), col);
    if (!surf) return;
    SDL_Texture* tex = SDL_CreateTextureFromSurface(ren, surf);
    SDL_Rect dst = {cx - surf->w/2, cy - surf->h/2, surf->w, surf->h};
    SDL_RenderCopy(ren, tex, nullptr, &dst);
    SDL_DestroyTexture(tex);
    SDL_FreeSurface(surf);
}

static void draw_button(SDL_Renderer* ren, SDL_Rect r,
                         const char* label, TTF_Font* font, bool selected) {
    set_color(ren, selected ? C_HIGHLIGHT : C_BTN_NORMAL);
    SDL_RenderFillRect(ren, &r);
    set_color(ren, C_BTN_BORDER);
    SDL_RenderDrawRect(ren, &r);
    if (font)
        draw_text_centered(ren, font, label,
                           selected ? C_TEXT_DARK : C_TEXT_WHITE,
                           r.x + r.w/2, r.y + r.h/2);
}

// ── Board (all x-coords offset by BOARD_OFFSET_X) ────────────────────────────

void draw_board(SDL_Renderer* ren,
                int sel_r, int sel_c,
                int dng_r, int dng_c,
                int lm_fr, int lm_fc,
                int lm_tr, int lm_tc) {
    set_color(ren, C_BG);
    SDL_RenderClear(ren);

    bool has_lm = (lm_fr >= 0);

    for (int r=0;r<8;r++) for (int c=0;c<8;c++) {
        bool light = (r+c) % 2 == 0;
        SDL_Color col;
        if (dng_r==r && dng_c==c)
            col = C_DANGER;
        else if (sel_r==r && sel_c==c)
            col = C_HIGHLIGHT;
        else if (has_lm && ((r==lm_fr && c==lm_fc) || (r==lm_tr && c==lm_tc)))
            col = light ? C_LAST_MV_LIGHT : C_LAST_MV_DARK;
        else
            col = light ? C_WHITE_SQ : C_BLACK_SQ;

        SDL_Rect sq = {c*SQUARE_SIZE + BOARD_OFFSET_X, r*SQUARE_SIZE, SQUARE_SIZE, SQUARE_SIZE};
        set_color(ren, col);
        SDL_RenderFillRect(ren, &sq);

        if (!s_font_sm) continue;
        SDL_Color tc = (col.r==C_WHITE_SQ.r) ? C_BLACK_SQ : C_WHITE_SQ;
        if (c==0) {
            char buf[3]; snprintf(buf,3,"%d",8-r);
            draw_text_centered(ren, s_font_sm, buf, tc,
                               BOARD_OFFSET_X + 10, r*SQUARE_SIZE+10);
        }
        if (r==7) {
            char buf[2] = {(char)('a'+c), 0};
            draw_text_centered(ren, s_font_sm, buf, tc,
                               c*SQUARE_SIZE + BOARD_OFFSET_X + SQUARE_SIZE-10,
                               r*SQUARE_SIZE+SQUARE_SIZE-10);
        }
    }
}

// ── Legal move dots ───────────────────────────────────────────────────────────

void draw_legal_moves(SDL_Renderer* ren, const std::vector<std::pair<int,int>>& sqs) {
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    set_color(ren, C_LEGAL);
    for (auto [r,c] : sqs) {
        int cx = c*SQUARE_SIZE + SQUARE_SIZE/2 + BOARD_OFFSET_X;
        int cy = r*SQUARE_SIZE + SQUARE_SIZE/2;
        fill_circle(ren, cx, cy, 15);
    }
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
}

// ── Pieces ────────────────────────────────────────────────────────────────────

void draw_pieces(SDL_Renderer* ren, const Board& board, const PieceImages& imgs) {
    for (int r=0;r<8;r++) for (int c=0;c<8;c++) {
        int8_t p = board.grid[r][c];
        if (p==EMPTY) continue;
        auto it = imgs.find((int)p);
        if (it==imgs.end()) continue;
        SDL_Rect dst = {c*SQUARE_SIZE + BOARD_OFFSET_X, r*SQUARE_SIZE, SQUARE_SIZE, SQUARE_SIZE};
        SDL_RenderCopy(ren, it->second, nullptr, &dst);
    }
}

// ── Promotion menu ────────────────────────────────────────────────────────────

static const int8_t PROMO_TYPES[4] = {W_QUEEN, W_ROOK, W_BISHOP, W_KNIGHT};

void draw_promotion_menu(SDL_Renderer* ren, int color,
                         const PieceImages& imgs, SDL_Rect rects[4]) {
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(ren, 0,0,0,160);
    SDL_Rect full = {0,0,WIDTH,HEIGHT};
    SDL_RenderFillRect(ren, &full);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);

    int panel_w = SQUARE_SIZE * 4;
    int x0 = BOARD_OFFSET_X + (SQUARE_SIZE * COLS - panel_w) / 2;
    int y0 = (HEIGHT - SQUARE_SIZE) / 2;

    for (int i=0;i<4;i++) {
        rects[i] = {x0 + i*SQUARE_SIZE, y0, SQUARE_SIZE, SQUARE_SIZE};
        SDL_Color bg = (i%2==0) ? C_WHITE_SQ : C_BLACK_SQ;
        set_color(ren, bg);
        SDL_RenderFillRect(ren, &rects[i]);

        int8_t pt = PROMO_TYPES[i];
        int    pv = (color==WHITE) ? (int)pt : -(int)pt;
        auto   it = imgs.find(pv);
        if (it != imgs.end())
            SDL_RenderCopy(ren, it->second, nullptr, &rects[i]);
    }
}

// ── AI thinking indicator ─────────────────────────────────────────────────────

void draw_thinking(SDL_Renderer* ren) {
    SDL_Rect badge = {WIDTH-180, HEIGHT-40, 170, 32};
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(ren, 40, 40, 40, 200);
    SDL_RenderFillRect(ren, &badge);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
    if (s_font_sm) {
        SDL_Color yellow = {255,220,100,255};
        draw_text_centered(ren, s_font_sm, "AI is thinking...", yellow,
                           badge.x + badge.w/2, badge.y + badge.h/2);
    }
}

// ── End screen ────────────────────────────────────────────────────────────────

void draw_end_screen(SDL_Renderer* ren, const std::string& msg) {
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(ren, 0,0,0,160);
    SDL_Rect full = {0,0,WIDTH,HEIGHT};
    SDL_RenderFillRect(ren, &full);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);

    int board_cx = BOARD_OFFSET_X + SQUARE_SIZE * COLS / 2;
    SDL_Color white = {255,255,255,255};
    SDL_Color grey  = {200,200,200,255};
    draw_text_centered(ren, s_font_lg, msg,             white, board_cx, HEIGHT/2);
    draw_text_centered(ren, s_font_sm, "Close to exit", grey,  board_cx, HEIGHT/2+60);
}

// ── Eval bar ──────────────────────────────────────────────────────────────────

void draw_eval_bar(SDL_Renderer* ren, int score) {
    static constexpr int MAX_SCORE = 1000;
    int capped = std::max(-MAX_SCORE, std::min(MAX_SCORE, score));

    // 0.0 = black winning fully, 0.5 = equal, 1.0 = white winning fully
    float white_frac = (float)(capped + MAX_SCORE) / (2.0f * MAX_SCORE);
    int   white_h    = (int)(HEIGHT * white_frac);
    int   black_h    = HEIGHT - white_h;

    // Black portion (top)
    SDL_SetRenderDrawColor(ren, 25, 25, 25, 255);
    SDL_Rect br = {0, 0, EVAL_BAR_W, black_h};
    SDL_RenderFillRect(ren, &br);

    // White portion (bottom)
    SDL_SetRenderDrawColor(ren, 220, 220, 220, 255);
    SDL_Rect wr = {0, black_h, EVAL_BAR_W, white_h};
    SDL_RenderFillRect(ren, &wr);

    // Dividing line
    SDL_SetRenderDrawColor(ren, 120, 120, 120, 255);
    SDL_RenderDrawLine(ren, 0, black_h, EVAL_BAR_W - 1, black_h);
}

// ── Start menu ────────────────────────────────────────────────────────────────

void draw_menu(SDL_Renderer* ren, bool vs_ai, int human_color, MenuRects& out) {
    set_color(ren, C_BG);
    SDL_RenderClear(ren);

    int cx = WIDTH / 2;

    // Title
    draw_text_centered(ren, s_font_lg, "CHESS", C_GOLD, cx, 130);

    // Separator
    SDL_SetRenderDrawColor(ren, 80, 75, 70, 255);
    SDL_RenderDrawLine(ren, 60, 178, WIDTH-60, 178);

    // Game mode section
    draw_text_centered(ren, s_font_sm, "GAME MODE", C_TEXT_WHITE, cx, 220);

    out.vs_ai      = {180, 250, 210, 55};
    out.two_player = {430, 250, 210, 55};
    draw_button(ren, out.vs_ai,      "vs Computer", s_font_md,  vs_ai);
    draw_button(ren, out.two_player, "2 Players",   s_font_md, !vs_ai);

    // Color choice (only when vs AI)
    if (vs_ai) {
        draw_text_centered(ren, s_font_sm, "PLAY AS", C_TEXT_WHITE, cx, 360);
        out.play_white = {210, 385, 175, 50};
        out.play_black = {435, 385, 175, 50};
        draw_button(ren, out.play_white, "White", s_font_md, human_color == WHITE);
        draw_button(ren, out.play_black, "Black", s_font_md, human_color == BLACK);
    } else {
        out.play_white = {};
        out.play_black = {};
    }

    // Start button
    out.start_game = {240, 530, 340, 60};
    set_color(ren, C_HIGHLIGHT);
    SDL_RenderFillRect(ren, &out.start_game);
    draw_text_centered(ren, s_font_md, "START GAME", C_TEXT_DARK,
                       out.start_game.x + out.start_game.w/2,
                       out.start_game.y + out.start_game.h/2);
}
