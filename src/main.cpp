#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>

#include <atomic>
#include <chrono>
#include <mutex>
#include <optional>
#include <string>
#include <thread>

#ifdef __APPLE__
#  include <mach-o/dyld.h>
#elif defined(__linux__)
#  include <unistd.h>
#endif

#include "constants.h"
#include "game/board.h"
#include "game/move_generator.h"
#include "engine/search.h"
#include "engine/evaluator.h"
#include "ui/renderer.h"
#include "ui/input_handler.h"

// ── Config ────────────────────────────────────────────────────────────────────
static constexpr int AI_DEPTH = 5;

// ── Helpers ───────────────────────────────────────────────────────────────────

static std::pair<std::string,int> check_game_over(const Board& board, int color) {
    if (is_checkmate(board, color)) {
        std::string winner = (color==WHITE) ? "Black wins!" : "White wins!";
        return {"Checkmate — " + winner, color};
    }
    if (is_stalemate(board, color))
        return {"Stalemate — draw.", -10};
    return {"", 0};
}

static std::string exe_dir() {
    char buf[4096] = {};
#ifdef __APPLE__
    uint32_t sz = sizeof(buf);
    _NSGetExecutablePath(buf, &sz);
#elif defined(__linux__)
    ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf)-1);
    if (n > 0) buf[n] = '\0';
#endif
    std::string p(buf);
    auto slash = p.find_last_of("/\\");
    return (slash != std::string::npos) ? p.substr(0, slash) : ".";
}

// ── Main ──────────────────────────────────────────────────────────────────────

int main(int /*argc*/, char* /*argv*/[]) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }
    if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) {
        SDL_Log("IMG_Init failed: %s", IMG_GetError());
        return 1;
    }
    if (TTF_Init() < 0) {
        SDL_Log("TTF_Init failed: %s", TTF_GetError());
        return 1;
    }

    SDL_Window*   window = SDL_CreateWindow("Chess",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        WIDTH, HEIGHT, SDL_WINDOW_SHOWN);
    SDL_Renderer* ren    = SDL_CreateRenderer(window, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);

    renderer_init(ren);
    std::string assets = exe_dir() + "/assets/pieces";
    PieceImages images = load_pieces(ren, assets);

    bool running = true;

    // ── Menu phase ────────────────────────────────────────────────────────────
    bool vs_ai_mode  = true;
    int  human_color = WHITE;
    bool menu_done   = false;
    MenuRects menu_rects{};

    auto rect_hit = [](SDL_Rect r, int x, int y) -> bool {
        return r.w > 0 && x>=r.x && x<r.x+r.w && y>=r.y && y<r.y+r.h;
    };

    while (running && !menu_done) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) { running = false; break; }
            if (ev.type == SDL_MOUSEBUTTONDOWN && running) {
                int mx = ev.button.x, my = ev.button.y;
                if (rect_hit(menu_rects.vs_ai,      mx, my)) vs_ai_mode  = true;
                if (rect_hit(menu_rects.two_player,  mx, my)) vs_ai_mode  = false;
                if (vs_ai_mode) {
                    if (rect_hit(menu_rects.play_white, mx, my)) human_color = WHITE;
                    if (rect_hit(menu_rects.play_black, mx, my)) human_color = BLACK;
                }
                if (rect_hit(menu_rects.start_game,  mx, my)) menu_done = true;
            }
        }
        if (!running) break;
        draw_menu(ren, vs_ai_mode, human_color, menu_rects);
        SDL_RenderPresent(ren);
        SDL_Delay(1000 / FPS);
    }

    // ── Game phase ────────────────────────────────────────────────────────────
    if (running) {
        // ai_color = 0 means no AI (2-player mode)
        int ai_color = vs_ai_mode ? -human_color : 0;

        Board board; board.init();
        int   current_turn = WHITE;
        std::optional<std::pair<int,int>> selected;
        std::optional<Move>               promotion_pending;
        std::string                       end_message;
        int                               danger_row = -1, danger_col = -1;
        int                               eval_score = 0;
        Move                              last_move  = NULL_MOVE;

        // ── AI threading ──────────────────────────────────────────────────────
        std::atomic<bool> ai_thinking{false};
        std::mutex        ai_mutex;
        Move              ai_result = NULL_MOVE;
        bool              ai_has_result = false;

        auto start_ai = [&]() {
            ai_thinking   = true;
            ai_has_result = false;
            Board copy       = board;
            int   color_copy = ai_color;
            std::thread([copy, color_copy, &ai_mutex, &ai_result,
                         &ai_has_result, &ai_thinking]() mutable {
                using Clock = std::chrono::steady_clock;
                auto t0 = Clock::now();
                Move m = get_best_move(copy, color_copy, AI_DEPTH);
                // ensure at least 1 second of visible "thinking"
                auto elapsed = Clock::now() - t0;
                if (elapsed < std::chrono::seconds(1))
                    std::this_thread::sleep_for(std::chrono::seconds(1) - elapsed);
                {
                    std::lock_guard<std::mutex> lock(ai_mutex);
                    ai_result     = m;
                    ai_has_result = true;
                }
                ai_thinking.store(false, std::memory_order_release);
            }).detach();
        };

        const int8_t PROMO_PIECES[4] = {W_QUEEN, W_ROOK, W_BISHOP, W_KNIGHT};
        SDL_Rect promo_rects[4] = {};

        while (running) {
            // ── Apply AI result (before deciding to start a new search) ───────
            if (!ai_thinking.load(std::memory_order_acquire)) {
                std::lock_guard<std::mutex> lock(ai_mutex);
                if (ai_has_result) {
                    if (ai_result.valid()) {
                        board.apply_move(ai_result);
                        last_move    = ai_result;
                        current_turn = -ai_color;
                        danger_row   = danger_col = -1;
                        eval_score   = evaluate(board);
                        auto [msg, kc] = check_game_over(board, current_turn);
                        end_message = msg;
                        if (!msg.empty() && kc == current_turn) {
                            int8_t king = (current_turn==WHITE) ? W_KING : B_KING;
                            for (int r=0;r<8&&danger_row<0;r++)
                                for (int c=0;c<8&&danger_row<0;c++)
                                    if (board.grid[r][c]==king)
                                        { danger_row=r; danger_col=c; }
                        }
                    }
                    ai_has_result = false;
                }
            }

            // ── Start AI if it's AI's turn ────────────────────────────────────
            if (ai_color != 0 && current_turn == ai_color
                    && !ai_thinking && !ai_has_result
                    && end_message.empty() && !promotion_pending.has_value())
                start_ai();

            // ── Events ───────────────────────────────────────────────────────
            SDL_Event ev;
            while (SDL_PollEvent(&ev)) {
                if (ev.type == SDL_QUIT) { running = false; break; }

                // Allow clicks when: 2-player mode OR it's the human's turn
                if (ev.type == SDL_MOUSEBUTTONDOWN
                        && (ai_color == 0 || current_turn != ai_color)
                        && !ai_thinking
                        && end_message.empty()) {

                    int mx = ev.button.x, my = ev.button.y;

                    if (promotion_pending.has_value()) {
                        for (int i=0;i<4;i++) {
                            if (mx>=promo_rects[i].x && mx<promo_rects[i].x+promo_rects[i].w &&
                                my>=promo_rects[i].y && my<promo_rects[i].y+promo_rects[i].h) {
                                int8_t pp = PROMO_PIECES[i];
                                last_move = *promotion_pending;
                                board.apply_move(*promotion_pending, pp);
                                promotion_pending.reset();
                                current_turn = -current_turn;
                                danger_row   = danger_col = -1;
                                eval_score   = evaluate(board);
                                auto [msg, kc] = check_game_over(board, current_turn);
                                end_message = msg;
                                if (!msg.empty() && kc == current_turn) {
                                    int8_t king = (current_turn==WHITE) ? W_KING : B_KING;
                                    for (int r=0;r<8&&danger_row<0;r++)
                                        for (int c=0;c<8&&danger_row<0;c++)
                                            if (board.grid[r][c]==king)
                                                { danger_row=r; danger_col=c; }
                                }
                                break;
                            }
                        }
                    } else {
                        auto res = handle_click(mx, my, board, selected, current_turn);
                        selected = res.selected;

                        if (res.promotion_pending.has_value()) {
                            promotion_pending = res.promotion_pending;
                        } else if (res.turn_changed) {
                            last_move    = res.last_move;
                            current_turn = -current_turn;
                            danger_row   = danger_col = -1;
                            eval_score   = evaluate(board);
                            auto [msg, kc] = check_game_over(board, current_turn);
                            end_message = msg;
                            if (!msg.empty() && kc == current_turn) {
                                int8_t king = (current_turn==WHITE) ? W_KING : B_KING;
                                for (int r=0;r<8&&danger_row<0;r++)
                                    for (int c=0;c<8&&danger_row<0;c++)
                                        if (board.grid[r][c]==king)
                                            { danger_row=r; danger_col=c; }
                            }
                        }
                    }
                }
            }

            // ── Render ───────────────────────────────────────────────────────
            draw_board(ren,
                selected.has_value() ? selected->first  : -1,
                selected.has_value() ? selected->second : -1,
                danger_row, danger_col,
                last_move.valid() ? (int)last_move.fr : -1,
                last_move.valid() ? (int)last_move.fc : -1,
                last_move.valid() ? (int)last_move.tr : -1,
                last_move.valid() ? (int)last_move.tc : -1);

            draw_eval_bar(ren, eval_score);

            if (selected.has_value()) {
                auto lm = get_legal_moves(board, selected->first, selected->second);
                draw_legal_moves(ren, lm);
            }

            draw_pieces(ren, board, images);

            if (promotion_pending.has_value())
                draw_promotion_menu(ren, current_turn, images, promo_rects);

            if (ai_thinking && ai_color != 0) draw_thinking(ren);

            if (!end_message.empty()) draw_end_screen(ren, end_message);

            SDL_RenderPresent(ren);
            SDL_Delay(1000 / FPS);
        }
    }

    // ── Cleanup ───────────────────────────────────────────────────────────────
    for (auto& [k,v] : images) SDL_DestroyTexture(v);
    renderer_quit();
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(window);
    TTF_Quit();
    IMG_Quit();
    SDL_Quit();
    return 0;
}
