#pragma once
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <unordered_map>
#include <vector>
#include <string>
#include "game/board.h"

// Piece images keyed by piece value (-6…-1, 1…6)
using PieceImages = std::unordered_map<int, SDL_Texture*>;

// Button rects returned by draw_menu for hit-testing in main
struct MenuRects {
    SDL_Rect vs_ai, two_player, play_white, play_black, start_game;
};

void     renderer_init(SDL_Renderer* ren);
void     renderer_quit();
PieceImages load_pieces(SDL_Renderer* ren, const std::string& assets_dir);

void draw_board       (SDL_Renderer* ren,
                       int selected_row, int selected_col,
                       int danger_row,   int danger_col,
                       int lm_fr = -1, int lm_fc = -1,
                       int lm_tr = -1, int lm_tc = -1);
void draw_legal_moves (SDL_Renderer* ren, const std::vector<std::pair<int,int>>& squares);
void draw_pieces      (SDL_Renderer* ren, const Board& board, const PieceImages& imgs);
void draw_promotion_menu(SDL_Renderer* ren, int color, const PieceImages& imgs,
                         SDL_Rect out_rects[4]);
void draw_thinking    (SDL_Renderer* ren);
void draw_end_screen  (SDL_Renderer* ren, const std::string& msg);
void draw_eval_bar    (SDL_Renderer* ren, int score);
void draw_menu        (SDL_Renderer* ren, bool vs_ai, int human_color, MenuRects& out_rects);
