#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <functional>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

// Core Framework (unchanged - Open/Closed Principle)
#include "BoardGame_Framework.h"

// Example & Completed Group / Individual Games
#include "XO_Game.h"
#include "G1-SUS.h"
#include "G2-Four-in-a-row.h"
#include "G3_5x5_tic_tac_toe.h"
#include "G4_word_tic_tac_toe.h"
#include "Misere_TicTacToe.h"
#include "Diamond_TicTacToe.h"
#include "G7_4_x_4_Tic_Tac_Toe.h"
#include "G8_Pyramid_Tic_Tac_Toe.h"
#include "NumericalBoard.h"
#include "G10_Obstacles_Tic_Tac_Toe.h"
#include "G11-InfinityTTT.h"
#include "G12-UltimateTTT.h"
#include "Memory_TicTacToe.h"

namespace {

    // ------------------------------------------------------------------------
    // Window / Control IDs & Timers
    // ------------------------------------------------------------------------
    constexpr int ID_GAME_LIST   = 101;
    constexpr int ID_P1_NAME     = 102;
    constexpr int ID_P1_TYPE     = 103;
    constexpr int ID_P2_NAME     = 104;
    constexpr int ID_P2_TYPE     = 105;
    constexpr int ID_BTN_START   = 106;

    constexpr UINT_PTR TIMER_AI_STEP = 1;
    constexpr UINT AI_STEP_DELAY_MS  = 350;

    // ------------------------------------------------------------------------
    // Game Categories / Kinds (used to tailor board shape & input controls)
    // ------------------------------------------------------------------------
    enum class GameKind {
        XO_EXAMPLE,
        NUMERICAL,      // Group #9  (Board<int>, 3x3, odd vs even 1..9)
        OBSTACLES,      // Group #10 (Board<char>, 6x6, '#' obstacle cells)
        MEMORY,         // Group #13 (Board<char>, 3x3, hidden marks until end)
        MISERE,         // Indiv #5  (Board<char>, 3x3, 3-in-a-row loses)
        DIAMOND,        // Indiv #6  (Board<char>, 5x5 diamond mask)
        FOUR_BY_FOUR,   // Indiv #7  (Board<char>, 4x4 piece sliding)
        PYRAMID,        // Indiv #8  (Board<char>, 3x5 pyramid mask, '.' blank)
        SUS,            // Indiv #1  (Board<char>, 3x3, P1='S' vs P2='U')
        FOUR_IN_A_ROW,  // Indiv #2  (Board<char>, 6x7, gravity column drop)
        FIVE_BY_FIVE,   // Indiv #3  (Board<char>, 5x5, most 3-in-a-row wins)
        WORD,           // Indiv #4  (Board<char>, 3x3, letters A-Z, dic.txt)
        INFINITY_TTT,   // Group #11 (Board<char>, 3x3, oldest mark vanishes after 6)
        ULTIMATE_TTT    // Group #12 (Board<char>, 9x9 meta-game)
    };

    // ------------------------------------------------------------------------
    // Type-Erased Session Adapter
    // Lets the GUI drive both GameEngine<char> and GameEngine<int> uniformly
    // without modifying BoardGame_Framework.h.
    // ------------------------------------------------------------------------
    class IGameSession {
    public:
        virtual ~IGameSession() = default;

        virtual int rows() const = 0;
        virtual int cols() const = 0;
        virtual int n_moves() const = 0;
        virtual bgf::GameStatus status() const = 0;
        virtual std::string status_message() const = 0;
        virtual std::string current_player_name() const = 0;
        virtual bgf::PlayerType current_player_type() const = 0;
        virtual int current_player_symbol_code() const = 0;
        virtual const bgf::Board<char>* as_char_board() const = 0;
        virtual std::vector<std::vector<std::string>> display_grid() const = 0;

        virtual bool submit_human_move(
            int r, int c, int symbol_or_value,
            std::optional<std::pair<int, int>> origin = std::nullopt) = 0;
        virtual bool step_ai() = 0;
    };

    template <typename T>
    class GameSession : public IGameSession {
    private:
        std::unique_ptr<bgf::GameEngine<T>> engine;

        static std::string format_cell(const T& val);

    public:
        explicit GameSession(std::unique_ptr<bgf::GameEngine<T>> eng)
            : engine(std::move(eng)) {}

        int rows() const override { return engine->get_board().get_rows(); }
        int cols() const override { return engine->get_board().get_columns(); }
        int n_moves() const override { return engine->get_board().get_n_moves(); }
        bgf::GameStatus status() const override { return engine->get_status(); }
        std::string status_message() const override { return engine->get_status_message(); }
        std::string current_player_name() const override { return engine->get_current_player().get_name(); }
        bgf::PlayerType current_player_type() const override { return engine->get_current_player().get_type(); }
        int current_player_symbol_code() const override { return static_cast<int>(engine->get_current_player().get_symbol()); }
        const bgf::Board<char>* as_char_board() const override { return nullptr; }

        std::vector<std::vector<std::string>> display_grid() const override {
            const auto matrix = engine->get_board().get_display_matrix();
            std::vector<std::vector<std::string>> out(matrix.size());
            for (size_t r = 0; r < matrix.size(); ++r) {
                out[r].reserve(matrix[r].size());
                for (size_t c = 0; c < matrix[r].size(); ++c) {
                    out[r].push_back(format_cell(matrix[r][c]));
                }
            }
            return out;
        }

        bool submit_human_move(
            int r, int c, int symbol_or_value,
            std::optional<std::pair<int, int>> origin) override {
            T sym = static_cast<T>(symbol_or_value);
            if (origin.has_value()) {
                return engine->submit_move(bgf::Move<T>(r, c, sym, origin->first, origin->second));
            }
            return engine->submit_move(bgf::Move<T>(r, c, sym));
        }

        bool step_ai() override {
            return engine->step_ai();
        }
    };

    template <>
    const bgf::Board<char>* GameSession<char>::as_char_board() const {
        return &engine->get_board();
    }

    template <>
    std::string GameSession<char>::format_cell(const char& val) {
        if (val == ' ' || val == '.' || val == '\0') return "";
        return std::string(1, val);
    }

    template <>
    std::string GameSession<int>::format_cell(const int& val) {
        if (val == 0) return "";
        return std::to_string(val);
    }

    // ------------------------------------------------------------------------
    // Game Registry Entry
    // ------------------------------------------------------------------------
    struct GameDefinition {
        GameKind kind;
        std::string title;
        std::string category_tag;
        std::string rules_hint;
        std::function<std::unique_ptr<IGameSession>(
            const std::string& p1_name, bgf::PlayerType p1_type,
            const std::string& p2_name, bgf::PlayerType p2_type,
            bool& out_ai_fallback)> factory;
    };

    template <typename BoardT, typename AIPlayerT>
    std::shared_ptr<bgf::Player<char>> make_char_player(
        const std::string& name, char symbol, bgf::PlayerType type) {
        if (type == bgf::PlayerType::RANDOM) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        }
        if (type == bgf::PlayerType::AI) {
            return std::make_shared<AIPlayerT>(name, symbol);
        }
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    }

    template <typename BoardT, typename AIPlayerT>
    std::unique_ptr<IGameSession> create_char_session(
        const std::string& p1_name, bgf::PlayerType p1_type,
        const std::string& p2_name, bgf::PlayerType p2_type,
        bool& out_ai_fallback,
        char sym1 = 'X', char sym2 = 'O') {
        out_ai_fallback = false;
        auto board = std::make_shared<BoardT>();
        auto p1 = make_char_player<BoardT, AIPlayerT>(p1_name, sym1, p1_type);
        auto p2 = make_char_player<BoardT, AIPlayerT>(p2_name, sym2, p2_type);
        auto engine = std::make_unique<bgf::GameEngine<char>>(board, std::array{ p1, p2 }, nullptr);
        return std::make_unique<GameSession<char>>(std::move(engine));
    }

    // Builds the list of all integrated games.
    std::vector<GameDefinition> BuildGameRegistry() {
        std::vector<GameDefinition> list;

        // 0. Framework Example: X-O
        list.push_back({
            GameKind::XO_EXAMPLE,
            "X-O Tic-Tac-Toe (Example)",
            "Framework Demo",
            "Standard 3x3 grid. Includes Minimax Smart AI.",
            [](const std::string& n1, bgf::PlayerType t1,
               const std::string& n2, bgf::PlayerType t2,
               bool& ai_fallback) -> std::unique_ptr<IGameSession> {
                return create_char_session<XOBoard, XOMinimaxPlayer>(n1, t1, n2, t2, ai_fallback);
            }
        });

        // 1. Individual Game #1: SUS
        list.push_back({
            GameKind::SUS,
            "#1 SUS",
            "Individual Game",
            "3x3 grid. Player 1 places 'S' and Player 2 places 'U' to form S-U-S sequences.",
            [](const std::string& n1, bgf::PlayerType t1,
               const std::string& n2, bgf::PlayerType t2,
               bool& ai_fallback) -> std::unique_ptr<IGameSession> {
                return create_char_session<SUS_Board, SUS_SmartPlayer>(n1, t1, n2, t2, ai_fallback, 'S', 'U');
            }
        });

        // 2. Individual Game #2: Four-in-a-Row
        list.push_back({
            GameKind::FOUR_IN_A_ROW,
            "#2 Four-in-a-Row",
            "Individual Game",
            "6x7 Connect-4 grid. Click any column to drop your mark into its lowest open cell.",
            [](const std::string& n1, bgf::PlayerType t1,
               const std::string& n2, bgf::PlayerType t2,
               bool& ai_fallback) -> std::unique_ptr<IGameSession> {
                return create_char_session<FourInARow_Board, FourInARow_SmartPlayer>(n1, t1, n2, t2, ai_fallback);
            }
        });

        // 3. Individual Game #3: 5x5 Tic-Tac-Toe
        list.push_back({
            GameKind::FIVE_BY_FIVE,
            "#3 5x5 Tic-Tac-Toe",
            "Individual Game",
            "5x5 grid (24 moves). Player with the most 3-in-a-row sequences wins.",
            [](const std::string& n1, bgf::PlayerType t1,
               const std::string& n2, bgf::PlayerType t2,
               bool& ai_fallback) -> std::unique_ptr<IGameSession> {
                return create_char_session<G3_5x5_tic_tac_toe, G3_5x5_SmartPlayer>(n1, t1, n2, t2, ai_fallback);
            }
        });

        // 4. Individual Game #4: Word Tic-Tac-Toe
        list.push_back({
            GameKind::WORD,
            "#4 Word Tic-Tac-Toe",
            "Individual Game",
            "3x3 grid. Pick a letter (A-Z) below or type a key, then click a cell to form a valid 3-letter word.",
            [](const std::string& n1, bgf::PlayerType t1,
               const std::string& n2, bgf::PlayerType t2,
               bool& ai_fallback) -> std::unique_ptr<IGameSession> {
                return create_char_session<G4_Word_tic_tac_toe, G4_Word_SmartPlayer>(n1, t1, n2, t2, ai_fallback, '1', '2');
            }
        });

        // 5. Individual Game #5: Misere Tic-Tac-Toe
        list.push_back({
            GameKind::MISERE,
            "#5 Misere Tic-Tac-Toe",
            "Individual Game",
            "3x3 grid. Avoid making 3-in-a-row of your own symbol — completing a line loses!",
            [](const std::string& n1, bgf::PlayerType t1,
               const std::string& n2, bgf::PlayerType t2,
               bool& ai_fallback) -> std::unique_ptr<IGameSession> {
                return create_char_session<MisereTicTacToeBoard, MisereSmartPlayer>(n1, t1, n2, t2, ai_fallback);
            }
        });

        // 6. Individual Game #6: Diamond Tic-Tac-Toe
        list.push_back({
            GameKind::DIAMOND,
            "#6 Diamond Tic-Tac-Toe",
            "Individual Game",
            "5x5 diamond grid. Win by forming a line of 3 AND a line of 4 in different directions.",
            [](const std::string& n1, bgf::PlayerType t1,
               const std::string& n2, bgf::PlayerType t2,
               bool& ai_fallback) -> std::unique_ptr<IGameSession> {
                return create_char_session<DiamondTicTacToeBoard, DiamondSmartPlayer>(n1, t1, n2, t2, ai_fallback);
            }
        });

        // 7. Individual Game #7: 4x4 Tic-Tac-Toe
        list.push_back({
            GameKind::FOUR_BY_FOUR,
            "#7 4x4 Tic-Tac-Toe",
            "Individual Game",
            "Click one of your tokens, then click an adjacent empty square to slide it. Align 3.",
            [](const std::string& n1, bgf::PlayerType t1,
               const std::string& n2, bgf::PlayerType t2,
               bool& ai_fallback) -> std::unique_ptr<IGameSession> {
                return create_char_session<bgf::FourByFourBoard, bgf::FourByFourSmartPlayer>(n1, t1, n2, t2, ai_fallback);
            }
        });

        // 8. Individual Game #8: Pyramid Tic-Tac-Toe
        list.push_back({
            GameKind::PYRAMID,
            "#8 Pyramid Tic-Tac-Toe",
            "Individual Game",
            "Pyramid board (1-3-5 cells). First player to align 3 marks horizontally, vertically, or diagonally wins.",
            [](const std::string& n1, bgf::PlayerType t1,
               const std::string& n2, bgf::PlayerType t2,
               bool& ai_fallback) -> std::unique_ptr<IGameSession> {
                return create_char_session<bgf::PyramidBoard, bgf::PyramidSmartPlayer>(n1, t1, n2, t2, ai_fallback);
            }
        });

        // 9. Group Game #9: Numerical Tic-Tac-Toe (Board<int>)
        list.push_back({
            GameKind::NUMERICAL,
            "#9 Numerical Tic-Tac-Toe",
            "Group Game",
            "Pick an unused number (P1: odd, P2: even) below, then click a cell. Line sum = 15 wins.",
            [](const std::string& n1, bgf::PlayerType t1,
               const std::string& n2, bgf::PlayerType t2,
               bool& ai_fallback) -> std::unique_ptr<IGameSession> {
                ai_fallback = false;
                auto make_num_player = [&](const std::string& name, int parity_sym, bgf::PlayerType t)
                    -> std::shared_ptr<bgf::Player<int>> {
                    if (t == bgf::PlayerType::RANDOM) {
                        return std::make_shared<bgf::RandomPlayer<int>>(name, parity_sym);
                    }
                    if (t == bgf::PlayerType::AI) {
                        return std::make_shared<NumericalSmartPlayer>(name, parity_sym);
                    }
                    return std::make_shared<bgf::Player<int>>(name, parity_sym, bgf::PlayerType::HUMAN);
                };
                auto board = std::make_shared<NumericalBoard>();
                auto p1 = make_num_player(n1, 1, t1);
                auto p2 = make_num_player(n2, 2, t2);
                auto eng = std::make_unique<bgf::GameEngine<int>>(board, std::array{ p1, p2 }, nullptr);
                return std::make_unique<GameSession<int>>(std::move(eng));
            }
        });

        // 10. Group Game #10: Obstacles Tic-Tac-Toe
        list.push_back({
            GameKind::OBSTACLES,
            "#10 Obstacles Tic-Tac-Toe",
            "Group Game",
            "6x6 grid. Two random '#' obstacles appear after each round. Align 4 to win.",
            [](const std::string& n1, bgf::PlayerType t1,
               const std::string& n2, bgf::PlayerType t2,
               bool& ai_fallback) -> std::unique_ptr<IGameSession> {
                return create_char_session<bgf::ObstaclesBoard, bgf::ObstaclesSmartPlayer>(n1, t1, n2, t2, ai_fallback);
            }
        });

        // 11. Group Game #11: Infinity Tic-Tac-Toe
        list.push_back({
            GameKind::INFINITY_TTT,
            "#11 Infinity Tic-Tac-Toe",
            "Group Game",
            "3x3 grid. After 6 moves, the oldest mark vanishes each turn. Align 3 before yours disappears!",
            [](const std::string& n1, bgf::PlayerType t1,
               const std::string& n2, bgf::PlayerType t2,
               bool& ai_fallback) -> std::unique_ptr<IGameSession> {
                return create_char_session<InfinityTTT_Board, InfinityTTT_SmartPlayer>(n1, t1, n2, t2, ai_fallback);
            }
        });

        // 12. Group Game #12: Ultimate Tic-Tac-Toe
        list.push_back({
            GameKind::ULTIMATE_TTT,
            "#12 Ultimate Tic-Tac-Toe",
            "Group Game",
            "9x9 meta-grid. Your cell sends the opponent to that sub-board. Win 3 sub-boards in a row!",
            [](const std::string& n1, bgf::PlayerType t1,
               const std::string& n2, bgf::PlayerType t2,
               bool& ai_fallback) -> std::unique_ptr<IGameSession> {
                return create_char_session<UltimateTTT_Board, UltimateTTT_SmartPlayer>(n1, t1, n2, t2, ai_fallback);
            }
        });

        // 13. Group Game #13: Memory Tic-Tac-Toe
        list.push_back({
            GameKind::MEMORY,
            "#13 Memory Tic-Tac-Toe",
            "Group Game",
            "3x3 grid. Marks stay hidden during play and reveal when the game ends.",
            [](const std::string& n1, bgf::PlayerType t1,
               const std::string& n2, bgf::PlayerType t2,
               bool& ai_fallback) -> std::unique_ptr<IGameSession> {
                return create_char_session<MemoryTicTacToeBoard, MemorySmartPlayer>(n1, t1, n2, t2, ai_fallback);
            }
        });

        return list;
    }

    // ------------------------------------------------------------------------
    // Interactive Tray Button (for Numerical 1..9, SUS S/U, Word A..Z)
    // ------------------------------------------------------------------------
    struct TrayOption {
        RECT rect{};
        int value = 0;
        std::string label;
        bool enabled = true;
    };

    // ------------------------------------------------------------------------
    // Global Application State
    // ------------------------------------------------------------------------
    struct AppState {
        std::vector<GameDefinition> games;
        int selected_game_index = 0;
        std::unique_ptr<IGameSession> session;

        // Sidebar child controls
        HWND list_games = nullptr;
        HWND edit_p1    = nullptr;
        HWND combo_p1   = nullptr;
        HWND edit_p2    = nullptr;
        HWND combo_p2   = nullptr;
        HWND btn_start  = nullptr;

        // GDI Resources
        HBRUSH brush_sidebar = nullptr;
        HFONT font_title     = nullptr;
        HFONT font_ui        = nullptr;
        HFONT font_ui_bold   = nullptr;
        HFONT font_hint      = nullptr;

        // Layout geometry (updated on resize / paint)
        RECT board_card_rect{};
        RECT board_grid_rect{};
        RECT tray_rect{};
        std::vector<std::vector<RECT>> cell_rects;
        std::vector<TrayOption> tray_options;

        // Contextual interaction state
        std::optional<std::pair<int, int>> hover_cell;
        std::optional<std::pair<int, int>> selected_origin; // Used by 4x4 sliding
        int selected_number = 1;                            // Used by Numerical
        char selected_sus_char = 'S';                       // Used by SUS
        char selected_word_char = 'A';                      // Used by Word

        // Status / feedback
        std::string feedback_banner;
        bool ai_fallback_active = false;
        bool gameover_notified = false;
    } g_app;

    // ------------------------------------------------------------------------
    // Helpers for Game Geometry & Rules
    // ------------------------------------------------------------------------
    const GameDefinition& CurrentGame() {
        return g_app.games[g_app.selected_game_index];
    }

    bool IsPlayableShapeCell(GameKind kind, int r, int c) {
        if (kind == GameKind::DIAMOND) {
            return std::abs(r - 2) + std::abs(c - 2) <= 2;
        }
        if (kind == GameKind::PYRAMID) {
            if (r == 0) return c == 2;
            if (r == 1) return c >= 1 && c <= 3;
            if (r == 2) return c >= 0 && c <= 4;
            return false;
        }
        return true;
    }

    bool IsObstacleCell(GameKind kind, const std::string& cell_text) {
        return kind == GameKind::OBSTACLES && cell_text == "#";
    }

    // Reads which numbers (1..9) are already on the Numerical board
    std::array<bool, 10> GetUsedNumbers(const std::vector<std::vector<std::string>>& grid) {
        std::array<bool, 10> used{};
        for (const auto& row : grid) {
            for (const auto& cell : row) {
                if (!cell.empty()) {
                    try {
                        int val = std::stoi(cell);
                        if (val >= 1 && val <= 9) used[val] = true;
                    } catch (...) {}
                }
            }
        }
        return used;
    }

    // Keeps Numerical selected_number valid for the current player's parity
    void SyncNumericalSelection() {
        if (!g_app.session || CurrentGame().kind != GameKind::NUMERICAL) return;
        const auto grid = g_app.session->display_grid();
        auto used = GetUsedNumbers(grid);
        bool want_odd = (g_app.session->current_player_symbol_code() % 2 != 0);

        if (g_app.selected_number >= 1 && g_app.selected_number <= 9 &&
            !used[g_app.selected_number] &&
            ((g_app.selected_number % 2 != 0) == want_odd)) {
            return;
        }

        for (int num = (want_odd ? 1 : 2); num <= 9; num += 2) {
            if (!used[num]) {
                g_app.selected_number = num;
                return;
            }
        }
    }

    std::string GetControlText(HWND ctrl) {
        int len = GetWindowTextLengthA(ctrl);
        if (len <= 0) return "";
        std::string buf(static_cast<size_t>(len) + 1, '\0');
        GetWindowTextA(ctrl, &buf[0], len + 1);
        buf.resize(static_cast<size_t>(len));
        return buf;
    }

    bgf::PlayerType GetComboPlayerType(HWND combo) {
        LRESULT sel = SendMessageA(combo, CB_GETCURSEL, 0, 0);
        if (sel == 1) return bgf::PlayerType::RANDOM;
        if (sel == 2) return bgf::PlayerType::AI;
        return bgf::PlayerType::HUMAN;
    }

    // ------------------------------------------------------------------------
    // AI Timer Control & Game Lifecycle
    // ------------------------------------------------------------------------
    void ScheduleAiTurnIfNeeded(HWND hwnd) {
        KillTimer(hwnd, TIMER_AI_STEP);
        if (!g_app.session) return;
        if (g_app.session->status() != bgf::GameStatus::IN_PROGRESS) return;
        if (g_app.session->current_player_type() != bgf::PlayerType::HUMAN) {
            SetTimer(hwnd, TIMER_AI_STEP, AI_STEP_DELAY_MS, nullptr);
        }
    }

    void StartSelectedGame(HWND hwnd) {
        KillTimer(hwnd, TIMER_AI_STEP);

        std::string p1_name = GetControlText(g_app.edit_p1);
        std::string p2_name = GetControlText(g_app.edit_p2);
        if (p1_name.empty()) p1_name = "Player 1";
        if (p2_name.empty()) p2_name = "Player 2";

        bgf::PlayerType p1_type = GetComboPlayerType(g_app.combo_p1);
        bgf::PlayerType p2_type = GetComboPlayerType(g_app.combo_p2);

        g_app.ai_fallback_active = false;
        g_app.selected_origin.reset();
        g_app.hover_cell.reset();
        g_app.gameover_notified = false;
        g_app.feedback_banner.clear();
        g_app.selected_number = 1;
        g_app.selected_sus_char = 'S';
        g_app.selected_word_char = 'A';

        g_app.session = CurrentGame().factory(
            p1_name, p1_type, p2_name, p2_type, g_app.ai_fallback_active);

        if (g_app.ai_fallback_active) {
            g_app.feedback_banner = "Smart AI not linked for this game yet — using Random Computer.";
        }

        SyncNumericalSelection();
        ScheduleAiTurnIfNeeded(hwnd);
        InvalidateRect(hwnd, nullptr, FALSE);
    }

    // ------------------------------------------------------------------------
    // Layout Computation (Responsive to Window Size)
    // ------------------------------------------------------------------------
    void UpdateBoardGeometry(HWND hwnd) {
        RECT client{};
        GetClientRect(hwnd, &client);

        constexpr int SIDEBAR_W = 290;
        constexpr int PAD = 20;

        g_app.board_card_rect = {
            SIDEBAR_W + PAD,
            PAD,
            std::max(SIDEBAR_W + PAD + 300, static_cast<int>(client.right) - PAD),
            std::max(PAD + 300, static_cast<int>(client.bottom) - PAD)
        };

        if (!g_app.session) return;

        int r_count = std::max(1, g_app.session->rows());
        int c_count = std::max(1, g_app.session->cols());
        GameKind kind = CurrentGame().kind;

        bool has_tray = (kind == GameKind::NUMERICAL ||
                         kind == GameKind::WORD);

        int top_header_h = 112;
        int bottom_tray_h = has_tray ? (kind == GameKind::WORD ? 105 : 74) : 28;

        int avail_w = (g_app.board_card_rect.right - g_app.board_card_rect.left) - 48;
        int avail_h = (g_app.board_card_rect.bottom - g_app.board_card_rect.top) - top_header_h - bottom_tray_h - 24;

        int gap = (kind == GameKind::ULTIMATE_TTT) ? 4 : 8;
        int sub_gap = (kind == GameKind::ULTIMATE_TTT) ? 10 : 0;
        int extra_w = sub_gap * 2;
        int extra_h = sub_gap * 2;

        int cell_w = (avail_w - gap * (c_count - 1) - extra_w) / c_count;
        int cell_h = (avail_h - gap * (r_count - 1) - extra_h) / r_count;
        int cell_size = std::max(28, std::min({ cell_w, cell_h, 110 }));

        int grid_w = c_count * cell_size + (c_count - 1) * gap + extra_w;
        int grid_h = r_count * cell_size + (r_count - 1) * gap + extra_h;

        int start_x = g_app.board_card_rect.left + ((g_app.board_card_rect.right - g_app.board_card_rect.left) - grid_w) / 2;
        int start_y = g_app.board_card_rect.top + top_header_h + std::max(0, (avail_h - grid_h) / 2);

        g_app.board_grid_rect = { start_x, start_y, start_x + grid_w, start_y + grid_h };

        g_app.cell_rects.assign(r_count, std::vector<RECT>(c_count));
        for (int r = 0; r < r_count; ++r) {
            for (int c = 0; c < c_count; ++c) {
                int bx_off = (kind == GameKind::ULTIMATE_TTT) ? (c / 3) * sub_gap : 0;
                int by_off = (kind == GameKind::ULTIMATE_TTT) ? (r / 3) * sub_gap : 0;
                int x = start_x + c * (cell_size + gap) + bx_off;
                int y = start_y + r * (cell_size + gap) + by_off;
                g_app.cell_rects[r][c] = { x, y, x + cell_size, y + cell_size };
            }
        }

        // Contextual input tray below the board
        g_app.tray_options.clear();
        if (has_tray) {
            int tray_y = g_app.board_card_rect.bottom - bottom_tray_h - 12;
            g_app.tray_rect = {
                g_app.board_card_rect.left + 20,
                tray_y,
                g_app.board_card_rect.right - 20,
                g_app.board_card_rect.bottom - 14
            };

            if (kind == GameKind::NUMERICAL) {
                const auto grid = g_app.session->display_grid();
                auto used = GetUsedNumbers(grid);
                bool want_odd = (g_app.session->current_player_symbol_code() % 2 != 0);
                std::vector<int> nums = want_odd ? std::vector<int>{1, 3, 5, 7, 9}
                                                 : std::vector<int>{2, 4, 6, 8};

                int btn_w = 46, btn_h = 40, b_gap = 10;
                int total_w = static_cast<int>(nums.size()) * btn_w + static_cast<int>(nums.size() - 1) * b_gap;
                int bx = g_app.tray_rect.left + ((g_app.tray_rect.right - g_app.tray_rect.left) - total_w) / 2;
                int by = g_app.tray_rect.top + 24;

                for (int num : nums) {
                    TrayOption opt;
                    opt.rect = { bx, by, bx + btn_w, by + btn_h };
                    opt.value = num;
                    opt.label = std::to_string(num);
                    opt.enabled = !used[num];
                    g_app.tray_options.push_back(opt);
                    bx += btn_w + b_gap;
                }
            }
            else if (kind == GameKind::SUS) {
                int btn_w = 72, btn_h = 40, b_gap = 16;
                int total_w = 2 * btn_w + b_gap;
                int bx = g_app.tray_rect.left + ((g_app.tray_rect.right - g_app.tray_rect.left) - total_w) / 2;
                int by = g_app.tray_rect.top + 24;
                for (char ch : { 'S', 'U' }) {
                    TrayOption opt;
                    opt.rect = { bx, by, bx + btn_w, by + btn_h };
                    opt.value = ch;
                    opt.label = std::string(1, ch);
                    opt.enabled = true;
                    g_app.tray_options.push_back(opt);
                    bx += btn_w + b_gap;
                }
            }
            else if (kind == GameKind::WORD) {
                // Two rows of 13 letters (A-M, N-Z)
                int btn_w = 34, btn_h = 30, b_gap = 5;
                int row_w = 13 * btn_w + 12 * b_gap;
                int start_bx = g_app.tray_rect.left + ((g_app.tray_rect.right - g_app.tray_rect.left) - row_w) / 2;
                int by = g_app.tray_rect.top + 24;
                for (int i = 0; i < 26; ++i) {
                    int row_i = i / 13;
                    int col_i = i % 13;
                    int x = start_bx + col_i * (btn_w + b_gap);
                    int y = by + row_i * (btn_h + 6);
                    char ch = static_cast<char>('A' + i);
                    TrayOption opt;
                    opt.rect = { x, y, x + btn_w, y + btn_h };
                    opt.value = ch;
                    opt.label = std::string(1, ch);
                    opt.enabled = true;
                    g_app.tray_options.push_back(opt);
                }
            }
        }
    }

    // ------------------------------------------------------------------------
    // Drawing Helpers (Double-Buffered GDI)
    // ------------------------------------------------------------------------
    void FillRoundedRect(HDC hdc, const RECT& r, int radius, COLORREF fill, COLORREF border, int border_w = 1) {
        HBRUSH br = CreateSolidBrush(fill);
        HPEN pen = CreatePen(PS_SOLID, border_w, border);
        HGDIOBJ old_br = SelectObject(hdc, br);
        HGDIOBJ old_pen = SelectObject(hdc, pen);
        RoundRect(hdc, r.left, r.top, r.right, r.bottom, radius, radius);
        SelectObject(hdc, old_br);
        SelectObject(hdc, old_pen);
        DeleteObject(br);
        DeleteObject(pen);
    }

    void DrawTextBox(HDC hdc, const std::string& text, RECT r, COLORREF color, HFONT font, UINT fmt) {
        HGDIOBJ old_font = SelectObject(hdc, font);
        SetTextColor(hdc, color);
        SetBkMode(hdc, TRANSPARENT);
        DrawTextA(hdc, text.c_str(), -1, &r, fmt);
        SelectObject(hdc, old_font);
    }

    void RenderWindow(HWND hwnd, HDC target_dc) {
        RECT client{};
        GetClientRect(hwnd, &client);
        int width = client.right - client.left;
        int height = client.bottom - client.top;
        if (width <= 0 || height <= 0) return;

        UpdateBoardGeometry(hwnd);

        // Offscreen buffer to eliminate flicker
        HDC mem_dc = CreateCompatibleDC(target_dc);
        HBITMAP mem_bmp = CreateCompatibleBitmap(target_dc, width, height);
        HGDIOBJ old_bmp = SelectObject(mem_dc, mem_bmp);

        // Window background
        HBRUSH bg_br = CreateSolidBrush(RGB(238, 242, 248));
        FillRect(mem_dc, &client, bg_br);
        DeleteObject(bg_br);

        // Sidebar panel background
        RECT sidebar_rect = { 0, 0, 290, height };
        HBRUSH sb_br = CreateSolidBrush(RGB(248, 250, 252));
        FillRect(mem_dc, &sidebar_rect, sb_br);
        DeleteObject(sb_br);

        HPEN div_pen = CreatePen(PS_SOLID, 1, RGB(214, 222, 234));
        HGDIOBJ old_pen = SelectObject(mem_dc, div_pen);
        MoveToEx(mem_dc, 290, 0, nullptr);
        LineTo(mem_dc, 290, height);
        SelectObject(mem_dc, old_pen);
        DeleteObject(div_pen);

        // Main right-side card
        FillRoundedRect(mem_dc, g_app.board_card_rect, 18,
            RGB(255, 255, 255), RGB(214, 222, 234), 1);

        if (g_app.session) {
            const GameDefinition& def = CurrentGame();
            const auto grid = g_app.session->display_grid();
            const bool is_over = (g_app.session->status() != bgf::GameStatus::IN_PROGRESS);

            // Header: Game Title + Category Badge
            RECT title_rc = {
                g_app.board_card_rect.left + 24,
                g_app.board_card_rect.top + 16,
                g_app.board_card_rect.right - 170,
                g_app.board_card_rect.top + 48
            };
            DrawTextBox(mem_dc, def.title, title_rc, RGB(15, 23, 42), g_app.font_title,
                DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

            RECT badge_rc = {
                g_app.board_card_rect.right - 156,
                g_app.board_card_rect.top + 18,
                g_app.board_card_rect.right - 22,
                g_app.board_card_rect.top + 44
            };
            FillRoundedRect(mem_dc, badge_rc, 12, RGB(239, 246, 255), RGB(191, 219, 254), 1);
            DrawTextBox(mem_dc, def.category_tag, badge_rc, RGB(29, 78, 216), g_app.font_hint,
                DT_CENTER | DT_VCENTER | DT_SINGLELINE);

            // Rules subtitle
            RECT hint_rc = {
                g_app.board_card_rect.left + 24,
                g_app.board_card_rect.top + 48,
                g_app.board_card_rect.right - 24,
                g_app.board_card_rect.top + 70
            };
            DrawTextBox(mem_dc, def.rules_hint, hint_rc, RGB(100, 116, 139), g_app.font_hint,
                DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

            // Turn / Status Pill
            std::string status_text;
            COLORREF pill_bg = RGB(241, 245, 249);
            COLORREF pill_border = RGB(203, 213, 225);
            COLORREF pill_fg = RGB(30, 41, 59);

            if (is_over) {
                status_text = "Game Over: " + g_app.session->status_message();
                if (g_app.session->status() == bgf::GameStatus::DRAW) {
                    pill_bg = RGB(254, 249, 195);
                    pill_border = RGB(250, 204, 21);
                    pill_fg = RGB(133, 77, 14);
                } else {
                    pill_bg = RGB(220, 252, 231);
                    pill_border = RGB(74, 222, 128);
                    pill_fg = RGB(22, 101, 52);
                }
            } else {
                std::ostringstream oss;
                oss << "Turn: " << g_app.session->current_player_name();
                if (def.kind == GameKind::NUMERICAL) {
                    oss << ((g_app.session->current_player_symbol_code() % 2 != 0) ? " (Odd)" : " (Even)");
                } else if (def.kind != GameKind::WORD) {
                    char sym = static_cast<char>(g_app.session->current_player_symbol_code());
                    if (sym >= 33 && sym <= 126) oss << " (" << sym << ")";
                }
                if (def.kind == GameKind::FIVE_BY_FIVE) {
                    oss << "   |   Moves: " << g_app.session->n_moves() << " / 24";
                } else if (def.kind == GameKind::SUS) {
                    if (const auto* sus = dynamic_cast<const SUS_Board*>(g_app.session->as_char_board())) {
                        oss << "   |   Score S: " << sus->get_score('S') << " - U: " << sus->get_score('U');
                    }
                } else if (def.kind == GameKind::ULTIMATE_TTT) {
                    if (const auto* ult = dynamic_cast<const UltimateTTT_Board*>(g_app.session->as_char_board())) {
                        if (ult->get_next_bx() == -1) {
                            oss << "   |   Target: Any available sub-board";
                        } else {
                            oss << "   |   Target sub-board: (" << ult->get_next_bx() << ", " << ult->get_next_by() << ")";
                        }
                    }
                }
                if (!g_app.feedback_banner.empty()) {
                    oss << "   —   " << g_app.feedback_banner;
                }
                status_text = oss.str();

                if (g_app.session->current_player_type() != bgf::PlayerType::HUMAN) {
                    pill_bg = RGB(238, 242, 255);
                    pill_border = RGB(165, 180, 252);
                    pill_fg = RGB(67, 56, 202);
                }
            }

            RECT status_rc = {
                g_app.board_card_rect.left + 24,
                g_app.board_card_rect.top + 74,
                g_app.board_card_rect.right - 24,
                g_app.board_card_rect.top + 104
            };
            FillRoundedRect(mem_dc, status_rc, 10, pill_bg, pill_border, 1);
            DrawTextBox(mem_dc, status_text, status_rc, pill_fg, g_app.font_ui_bold,
                DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

            // Board cells
            int rows = g_app.session->rows();
            int cols = g_app.session->cols();
            int cell_size = g_app.cell_rects[0][0].right - g_app.cell_rects[0][0].left;
            int sym_font_px = std::max(18, static_cast<int>(cell_size * 0.50));
            HFONT sym_font = CreateFontA(sym_font_px, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

            char current_sym = static_cast<char>(g_app.session->current_player_symbol_code());

            // Ultimate Tic-Tac-Toe sub-board frames
            const UltimateTTT_Board* ult_board = (def.kind == GameKind::ULTIMATE_TTT)
                ? dynamic_cast<const UltimateTTT_Board*>(g_app.session->as_char_board())
                : nullptr;
            if (ult_board && rows == 9 && cols == 9) {
                for (int bx = 0; bx < 3; ++bx) {
                    for (int by = 0; by < 3; ++by) {
                        RECT tl = g_app.cell_rects[bx * 3][by * 3];
                        RECT br = g_app.cell_rects[bx * 3 + 2][by * 3 + 2];
                        RECT sub_rc = { tl.left - 4, tl.top - 4, br.right + 4, br.bottom + 4 };
                        char winner = ult_board->get_main_cell(bx, by);
                        bool is_target = !is_over && (
                            (ult_board->get_next_bx() == -1 && winner == ' ') ||
                            (ult_board->get_next_bx() == bx && ult_board->get_next_by() == by));

                        COLORREF sb_fill = RGB(248, 250, 252);
                        COLORREF sb_border = RGB(203, 213, 225);
                        int sb_w = 1;
                        if (winner == 'X') {
                            sb_fill = RGB(239, 246, 255);
                            sb_border = RGB(59, 130, 246);
                            sb_w = 2;
                        } else if (winner == 'O') {
                            sb_fill = RGB(255, 241, 242);
                            sb_border = RGB(244, 63, 94);
                            sb_w = 2;
                        } else if (is_target) {
                            sb_fill = RGB(236, 253, 245);
                            sb_border = RGB(16, 185, 129);
                            sb_w = 2;
                        }
                        FillRoundedRect(mem_dc, sub_rc, 10, sb_fill, sb_border, sb_w);
                    }
                }
            }

            for (int r = 0; r < rows; ++r) {
                for (int c = 0; c < cols; ++c) {
                    if (!IsPlayableShapeCell(def.kind, r, c)) continue;

                    const RECT& cr = g_app.cell_rects[r][c];
                    const std::string& val = grid[r][c];
                    bool is_obstacle = IsObstacleCell(def.kind, val);
                    bool is_hovered = g_app.hover_cell && g_app.hover_cell->first == r && g_app.hover_cell->second == c;
                    bool is_origin = g_app.selected_origin && g_app.selected_origin->first == r && g_app.selected_origin->second == c;

                    // Highlight valid adjacent empty targets in 4x4 Tic-Tac-Toe
                    bool is_4x4_target = false;
                    if (def.kind == GameKind::FOUR_BY_FOUR && g_app.selected_origin && val.empty()) {
                        int dr = std::abs(r - g_app.selected_origin->first);
                        int dc = std::abs(c - g_app.selected_origin->second);
                        is_4x4_target = (dr + dc == 1);
                    }

                    bool is_ult_target = false;
                    if (ult_board && !is_over && val.empty()) {
                        int bx = r / 3;
                        int by = c / 3;
                        if (ult_board->get_main_cell(bx, by) == ' ' &&
                            (ult_board->get_next_bx() == -1 ||
                             (ult_board->get_next_bx() == bx && ult_board->get_next_by() == by))) {
                            is_ult_target = true;
                        }
                    }

                    COLORREF cell_bg = RGB(248, 250, 252);
                    COLORREF cell_border = RGB(203, 213, 225);
                    int border_w = 2;

                    if (is_obstacle) {
                        cell_bg = RGB(51, 65, 85);
                        cell_border = RGB(30, 41, 59);
                    } else if (is_origin) {
                        cell_bg = RGB(254, 243, 199);
                        cell_border = RGB(217, 119, 6);
                        border_w = 3;
                    } else if (is_4x4_target) {
                        cell_bg = is_hovered ? RGB(187, 247, 208) : RGB(220, 252, 231);
                        cell_border = RGB(22, 163, 74);
                        border_w = 2;
                    } else if (is_ult_target) {
                        cell_bg = is_hovered ? RGB(209, 250, 229) : RGB(255, 255, 255);
                        cell_border = is_hovered ? RGB(16, 185, 129) : RGB(167, 243, 208);
                        border_w = 1;
                    } else if (is_hovered && !is_over) {
                        cell_bg = RGB(239, 246, 255);
                        cell_border = RGB(96, 165, 250);
                    }

                    // Four-in-a-Row renders circular slots; others render rounded squares
                    int radius = (def.kind == GameKind::FOUR_IN_A_ROW) ? cell_size : (ult_board ? 6 : 14);
                    FillRoundedRect(mem_dc, cr, radius, cell_bg, cell_border, border_w);

                    if (def.kind == GameKind::MEMORY && !is_over && val.empty()) {
                        DrawTextBox(mem_dc, "?", cr, RGB(203, 213, 225), sym_font,
                            DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                    } else if (!val.empty()) {
                        COLORREF fg = RGB(30, 41, 59);
                        if (is_obstacle) {
                            fg = RGB(148, 163, 184);
                        } else if (val == "X" || val == "S") {
                            fg = RGB(37, 99, 235);
                        } else if (val == "O" || val == "U") {
                            fg = RGB(225, 29, 72);
                        } else if (def.kind == GameKind::NUMERICAL) {
                            int num = 0;
                            try { num = std::stoi(val); } catch (...) {}
                            fg = (num % 2 != 0) ? RGB(37, 99, 235) : RGB(225, 29, 72);
                        } else if (def.kind == GameKind::FOUR_BY_FOUR && val[0] == current_sym && !g_app.selected_origin) {
                            // Subtle tint remains readable
                            fg = (val == "X") ? RGB(37, 99, 235) : RGB(225, 29, 72);
                        }
                        DrawTextBox(mem_dc, val, cr, fg, sym_font, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                    }
                }
            }
            DeleteObject(sym_font);

            // Contextual Input Tray (Numerical numbers / SUS S-U / Word A-Z)
            if (!g_app.tray_options.empty()) {
                std::string tray_title;
                if (def.kind == GameKind::NUMERICAL)      tray_title = "Select an available number to place:";
                else if (def.kind == GameKind::SUS)       tray_title = "Select letter ('S' or 'U') to place:";
                else if (def.kind == GameKind::WORD)      tray_title = "Select or type a letter (A-Z) to place:";

                RECT tray_lbl = {
                    g_app.tray_rect.left, g_app.tray_rect.top,
                    g_app.tray_rect.right, g_app.tray_rect.top + 20
                };
                DrawTextBox(mem_dc, tray_title, tray_lbl, RGB(71, 85, 105), g_app.font_hint,
                    DT_CENTER | DT_VCENTER | DT_SINGLELINE);

                for (const auto& opt : g_app.tray_options) {
                    bool is_selected = false;
                    if (def.kind == GameKind::NUMERICAL) is_selected = (opt.value == g_app.selected_number);
                    else if (def.kind == GameKind::SUS)  is_selected = (opt.value == g_app.selected_sus_char);
                    else if (def.kind == GameKind::WORD) is_selected = (opt.value == g_app.selected_word_char);

                    COLORREF obg = opt.enabled ? RGB(248, 250, 252) : RGB(226, 232, 240);
                    COLORREF obdr = opt.enabled ? RGB(203, 213, 225) : RGB(203, 213, 225);
                    COLORREF ofg = opt.enabled ? RGB(30, 41, 59) : RGB(148, 163, 184);

                    if (is_selected && opt.enabled) {
                        obg = RGB(37, 99, 235);
                        obdr = RGB(29, 78, 216);
                        ofg = RGB(255, 255, 255);
                    }
                    FillRoundedRect(mem_dc, opt.rect, 8, obg, obdr, 1);
                    DrawTextBox(mem_dc, opt.label, opt.rect, ofg, g_app.font_ui_bold,
                        DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                }
            }
        }

        BitBlt(target_dc, 0, 0, width, height, mem_dc, 0, 0, SRCCOPY);
        SelectObject(mem_dc, old_bmp);
        DeleteObject(mem_bmp);
        DeleteDC(mem_dc);
    }

    // ------------------------------------------------------------------------
    // Mouse Hit-Testing & Move Submission
    // ------------------------------------------------------------------------
    std::optional<std::pair<int, int>> HitTestBoard(int mx, int my) {
        if (!g_app.session) return std::nullopt;
        GameKind kind = CurrentGame().kind;
        for (size_t r = 0; r < g_app.cell_rects.size(); ++r) {
            for (size_t c = 0; c < g_app.cell_rects[r].size(); ++c) {
                if (!IsPlayableShapeCell(kind, static_cast<int>(r), static_cast<int>(c))) continue;
                POINT pt{ mx, my };
                if (PtInRect(&g_app.cell_rects[r][c], pt)) {
                    return std::make_pair(static_cast<int>(r), static_cast<int>(c));
                }
            }
        }
        return std::nullopt;
    }

    bool HandleTrayClick(int mx, int my) {
        if (g_app.tray_options.empty()) return false;
        POINT pt{ mx, my };
        GameKind kind = CurrentGame().kind;

        for (const auto& opt : g_app.tray_options) {
            if (opt.enabled && PtInRect(&opt.rect, pt)) {
                if (kind == GameKind::NUMERICAL) g_app.selected_number = opt.value;
                else if (kind == GameKind::SUS)  g_app.selected_sus_char = static_cast<char>(opt.value);
                else if (kind == GameKind::WORD) g_app.selected_word_char = static_cast<char>(opt.value);
                return true;
            }
        }
        return false;
    }

    void CheckAndNotifyGameOver(HWND hwnd) {
        if (!g_app.session || g_app.gameover_notified) return;
        if (g_app.session->status() != bgf::GameStatus::IN_PROGRESS) {
            g_app.gameover_notified = true;
            InvalidateRect(hwnd, nullptr, FALSE);
            UpdateWindow(hwnd);
            std::string msg = g_app.session->status_message();
            MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK | MB_ICONINFORMATION);
        }
    }

    void HandleBoardClick(HWND hwnd, int r, int c) {
        if (!g_app.session) return;
        if (g_app.session->status() != bgf::GameStatus::IN_PROGRESS) return;
        if (g_app.session->current_player_type() != bgf::PlayerType::HUMAN) return;

        GameKind kind = CurrentGame().kind;
        const auto grid = g_app.session->display_grid();
        g_app.feedback_banner.clear();

        bool move_accepted = false;

        if (kind == GameKind::FOUR_BY_FOUR) {
            char active_sym = static_cast<char>(g_app.session->current_player_symbol_code());
            std::string active_str(1, active_sym);

            // Step 1: Select or switch origin piece
            if (grid[r][c] == active_str) {
                if (g_app.selected_origin && g_app.selected_origin->first == r && g_app.selected_origin->second == c) {
                    g_app.selected_origin.reset();
                } else {
                    g_app.selected_origin = std::make_pair(r, c);
                }
                InvalidateRect(hwnd, nullptr, FALSE);
                return;
            }

            // Step 2: Slide selected piece to clicked adjacent empty cell
            if (!g_app.selected_origin) {
                g_app.feedback_banner = "Select one of your own pieces first.";
                InvalidateRect(hwnd, nullptr, FALSE);
                return;
            }

            move_accepted = g_app.session->submit_human_move(
                r, c, static_cast<int>(active_sym), g_app.selected_origin);
            if (move_accepted) {
                g_app.selected_origin.reset();
            } else {
                g_app.feedback_banner = "Invalid move — pick an adjacent empty square.";
            }
        }
        else if (kind == GameKind::NUMERICAL) {
            SyncNumericalSelection();
            move_accepted = g_app.session->submit_human_move(r, c, g_app.selected_number);
            if (!move_accepted) {
                g_app.feedback_banner = "Invalid move — choose an empty cell and valid number.";
            } else {
                SyncNumericalSelection();
            }
        }
        else if (kind == GameKind::FOUR_IN_A_ROW) {
            // Drop into the lowest empty row of the clicked column
            int target_row = -1;
            for (int rr = g_app.session->rows() - 1; rr >= 0; --rr) {
                if (grid[rr][c].empty()) {
                    target_row = rr;
                    break;
                }
            }
            if (target_row >= 0) {
                move_accepted = g_app.session->submit_human_move(
                    target_row, c, g_app.session->current_player_symbol_code());
            }
            if (!move_accepted) {
                g_app.feedback_banner = "That column is full!";
            }
        }
        else if (kind == GameKind::SUS) {
            move_accepted = g_app.session->submit_human_move(
                r, c, g_app.session->current_player_symbol_code());
            if (!move_accepted) {
                g_app.feedback_banner = "Invalid move — choose an empty square.";
            }
        }
        else if (kind == GameKind::WORD) {
            move_accepted = g_app.session->submit_human_move(
                r, c, static_cast<int>(g_app.selected_word_char));
            if (!move_accepted) {
                g_app.feedback_banner = "Invalid move — choose an empty square.";
            }
        }
        else {
            // Standard placement games (XO, Obstacles, Memory, Misere, Diamond, Pyramid, 5x5)
            move_accepted = g_app.session->submit_human_move(
                r, c, g_app.session->current_player_symbol_code());
            if (!move_accepted) {
                g_app.feedback_banner = (kind == GameKind::MEMORY)
                    ? "That hidden cell is already occupied!"
                    : "Invalid cell — choose an empty square.";
            }
        }

        InvalidateRect(hwnd, nullptr, FALSE);
        if (move_accepted) {
            CheckAndNotifyGameOver(hwnd);
            ScheduleAiTurnIfNeeded(hwnd);
        }
    }

    // ------------------------------------------------------------------------
    // Sidebar Creation
    // ------------------------------------------------------------------------
    void CreateSidebarControls(HWND hwnd) {
        auto make_label = [&](const char* text, int x, int y, int w, int h) {
            HWND lbl = CreateWindowA("STATIC", text, WS_VISIBLE | WS_CHILD,
                x, y, w, h, hwnd, nullptr, nullptr, nullptr);
            SendMessageA(lbl, WM_SETFONT, (WPARAM)g_app.font_ui_bold, TRUE);
        };

        auto make_type_combo = [&](int id, int x, int y, int w) -> HWND {
            HWND cb = CreateWindowA("COMBOBOX", "",
                WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL,
                x, y, w, 120, hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
            SendMessageA(cb, WM_SETFONT, (WPARAM)g_app.font_ui, TRUE);
            SendMessageA(cb, CB_ADDSTRING, 0, (LPARAM)"Human");
            SendMessageA(cb, CB_ADDSTRING, 0, (LPARAM)"Random Computer");
            SendMessageA(cb, CB_ADDSTRING, 0, (LPARAM)"Smart AI");
            SendMessageA(cb, CB_SETCURSEL, 0, 0);
            return cb;
        };

        make_label("Select Game", 18, 16, 254, 20);
        g_app.list_games = CreateWindowExA(WS_EX_CLIENTEDGE, "LISTBOX", "",
            WS_VISIBLE | WS_CHILD | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
            18, 40, 254, 260, hwnd, (HMENU)(INT_PTR)ID_GAME_LIST, nullptr, nullptr);
        SendMessageA(g_app.list_games, WM_SETFONT, (WPARAM)g_app.font_ui, TRUE);

        for (const auto& g : g_app.games) {
            SendMessageA(g_app.list_games, LB_ADDSTRING, 0, (LPARAM)g.title.c_str());
        }
        SendMessageA(g_app.list_games, LB_SETCURSEL, 0, 0);

        // Player 1 Setup
        make_label("Player 1 Name", 18, 316, 254, 20);
        g_app.edit_p1 = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "Player 1",
            WS_VISIBLE | WS_CHILD | ES_AUTOHSCROLL,
            18, 338, 254, 26, hwnd, (HMENU)(INT_PTR)ID_P1_NAME, nullptr, nullptr);
        SendMessageA(g_app.edit_p1, WM_SETFONT, (WPARAM)g_app.font_ui, TRUE);

        make_label("Player 1 Type", 18, 372, 254, 20);
        g_app.combo_p1 = make_type_combo(ID_P1_TYPE, 18, 394, 254);

        // Player 2 Setup
        make_label("Player 2 Name", 18, 434, 254, 20);
        g_app.edit_p2 = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "Player 2",
            WS_VISIBLE | WS_CHILD | ES_AUTOHSCROLL,
            18, 456, 254, 26, hwnd, (HMENU)(INT_PTR)ID_P2_NAME, nullptr, nullptr);
        SendMessageA(g_app.edit_p2, WM_SETFONT, (WPARAM)g_app.font_ui, TRUE);

        make_label("Player 2 Type", 18, 490, 254, 20);
        g_app.combo_p2 = make_type_combo(ID_P2_TYPE, 18, 512, 254);
        // Default Player 2 to Smart AI on initial launch so the X-O demo is ready immediately
        SendMessageA(g_app.combo_p2, CB_SETCURSEL, 2, 0);

        g_app.btn_start = CreateWindowA("BUTTON", "Start / Restart Game",
            WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
            18, 558, 254, 38, hwnd, (HMENU)(INT_PTR)ID_BTN_START, nullptr, nullptr);
        SendMessageA(g_app.btn_start, WM_SETFONT, (WPARAM)g_app.font_ui_bold, TRUE);
    }

    // ------------------------------------------------------------------------
    // Window Procedure
    // ------------------------------------------------------------------------
    LRESULT CALLBACK MainWindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        switch (msg) {
        case WM_CREATE: {
            g_app.games = BuildGameRegistry();
            g_app.brush_sidebar = CreateSolidBrush(RGB(248, 250, 252));
            g_app.font_title = CreateFontA(24, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
            g_app.font_ui = CreateFontA(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
            g_app.font_ui_bold = CreateFontA(16, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
            g_app.font_hint = CreateFontA(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

            CreateSidebarControls(hwnd);
            StartSelectedGame(hwnd);
            return 0;
        }

        case WM_CTLCOLORSTATIC: {
            HDC hdc = (HDC)wParam;
            SetBkColor(hdc, RGB(248, 250, 252));
            SetTextColor(hdc, RGB(30, 41, 59));
            return (LRESULT)g_app.brush_sidebar;
        }

        case WM_ERASEBKGND:
            return 1; // Double-buffered in WM_PAINT

        case WM_SIZE:
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;

        case WM_GETMINMAXINFO: {
            MINMAXINFO* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
            mmi->ptMinTrackSize.x = 860;
            mmi->ptMinTrackSize.y = 640;
            return 0;
        }

        case WM_COMMAND: {
            int id = LOWORD(wParam);
            int code = HIWORD(wParam);

            if (id == ID_GAME_LIST && code == LBN_SELCHANGE) {
                LRESULT sel = SendMessageA(g_app.list_games, LB_GETCURSEL, 0, 0);
                if (sel != LB_ERR && sel >= 0 && sel < static_cast<LRESULT>(g_app.games.size())) {
                    g_app.selected_game_index = static_cast<int>(sel);
                    StartSelectedGame(hwnd);
                }
            } else if (id == ID_BTN_START) {
                StartSelectedGame(hwnd);
            } else if ((id == ID_P1_TYPE || id == ID_P2_TYPE) && code == CBN_SELCHANGE) {
                StartSelectedGame(hwnd);
            }
            return 0;
        }

        case WM_MOUSEMOVE: {
            int mx = static_cast<int>(static_cast<short>(LOWORD(lParam)));
            int my = static_cast<int>(static_cast<short>(HIWORD(lParam)));
            auto hit = HitTestBoard(mx, my);
            if (hit != g_app.hover_cell) {
                g_app.hover_cell = hit;
                InvalidateRect(hwnd, &g_app.board_card_rect, FALSE);
            }
            return 0;
        }

        case WM_LBUTTONDOWN: {
            SetFocus(hwnd); // Allows keyboard shortcuts (A-Z in Word Tic-Tac-Toe)
            int mx = static_cast<int>(static_cast<short>(LOWORD(lParam)));
            int my = static_cast<int>(static_cast<short>(HIWORD(lParam)));

            if (HandleTrayClick(mx, my)) {
                InvalidateRect(hwnd, &g_app.board_card_rect, FALSE);
                return 0;
            }

            if (auto hit = HitTestBoard(mx, my)) {
                HandleBoardClick(hwnd, hit->first, hit->second);
            }
            return 0;
        }

        case WM_CHAR: {
            if (g_app.session && CurrentGame().kind == GameKind::WORD) {
                char ch = static_cast<char>(std::toupper(static_cast<unsigned char>(wParam)));
                if (ch >= 'A' && ch <= 'Z') {
                    g_app.selected_word_char = ch;
                    InvalidateRect(hwnd, &g_app.board_card_rect, FALSE);
                }
            }
            return 0;
        }

        case WM_TIMER: {
            if (wParam == TIMER_AI_STEP) {
                KillTimer(hwnd, TIMER_AI_STEP);
                if (g_app.session &&
                    g_app.session->status() == bgf::GameStatus::IN_PROGRESS &&
                    g_app.session->current_player_type() != bgf::PlayerType::HUMAN) {
                    if (g_app.session->step_ai()) {
                        SyncNumericalSelection();
                        InvalidateRect(hwnd, nullptr, FALSE);
                        CheckAndNotifyGameOver(hwnd);
                        ScheduleAiTurnIfNeeded(hwnd);
                    }
                }
            }
            return 0;
        }

        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC hdc = BeginPaint(hwnd, &ps);
            RenderWindow(hwnd, hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_DESTROY: {
            KillTimer(hwnd, TIMER_AI_STEP);
            if (g_app.brush_sidebar) DeleteObject(g_app.brush_sidebar);
            if (g_app.font_title)    DeleteObject(g_app.font_title);
            if (g_app.font_ui)       DeleteObject(g_app.font_ui);
            if (g_app.font_ui_bold)  DeleteObject(g_app.font_ui_bold);
            if (g_app.font_hint)     DeleteObject(g_app.font_hint);
            PostQuitMessage(0);
            return 0;
        }
        }

        return DefWindowProcA(hwnd, msg, wParam, lParam);
    }

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    WNDCLASSA wc{};
    wc.lpfnWndProc = MainWindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "BoardGamesSuiteWindow";
    wc.hCursor = LoadCursorA(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA(
        "BoardGamesSuiteWindow",
        "CS213 Board Games Suite (Win32 GUI)",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 1020, 720,
        nullptr, nullptr, hInstance, nullptr);

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return static_cast<int>(msg.wParam);
}
