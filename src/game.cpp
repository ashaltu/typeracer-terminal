#include "game.hpp"

#include <chrono>
#include <locale.h>
#include <thread>

#include "constants.hpp"
#include "menu_state.hpp"
#include "utils.hpp"

namespace typeracer {

Game::Game()
    : terminal_width_(0),
      terminal_height_(0),
      running_(false),
      ncurses_initialized_(false) {
    // Set locale for Unicode support
    setlocale(LC_ALL, "");

    // Initialize language adapter from settings
    SetLanguage(settings_manager_.GetSettings().language);
}

Game::~Game() {
    CleanupNcurses();
}

void Game::InitNcurses() {
    if (ncurses_initialized_) {
        return;
    }

    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    nodelay(stdscr, TRUE);
    curs_set(0);  // Hide cursor

    if (has_colors()) {
        start_color();
        use_default_colors();
        InitColors();
    }

    ncurses_initialized_ = true;
    UpdateTerminalSize();
}

void Game::CleanupNcurses() {
    if (ncurses_initialized_) {
        endwin();
        ncurses_initialized_ = false;
    }
}

void Game::InitColors() {
    init_pair(constants::kColorDefault, COLOR_WHITE, -1);
    init_pair(constants::kColorError, COLOR_RED, -1);
    init_pair(constants::kColorSuccess, COLOR_GREEN, -1);
    init_pair(constants::kColorHighlight, COLOR_CYAN, -1);
    init_pair(constants::kColorCountdown, COLOR_YELLOW, -1);
    init_pair(constants::kColorTrackGreen, COLOR_GREEN, -1);
    init_pair(constants::kColorDimmed, COLOR_BLACK, -1);
}

void Game::UpdateTerminalSize() {
    getmaxyx(stdscr, terminal_height_, terminal_width_);
}

bool Game::IsTerminalSizeValid() const {
    return terminal_width_ >= constants::kMinTerminalWidth &&
           terminal_height_ >= constants::kMinTerminalHeight;
}

void Game::DrawSizeWarning() {
    clear();
    std::string msg1 = "Terminal too small!";
    std::string msg2 = "Minimum: " + std::to_string(constants::kMinTerminalWidth) +
                       "x" + std::to_string(constants::kMinTerminalHeight);
    std::string msg3 = "Current: " + std::to_string(terminal_width_) + "x" +
                       std::to_string(terminal_height_);

    int y = terminal_height_ / 2 - 1;
    int x1 = (terminal_width_ - static_cast<int>(msg1.length())) / 2;
    int x2 = (terminal_width_ - static_cast<int>(msg2.length())) / 2;
    int x3 = (terminal_width_ - static_cast<int>(msg3.length())) / 2;

    attron(COLOR_PAIR(constants::kColorError) | A_BOLD);
    mvprintw(y, x1 > 0 ? x1 : 0, "%s", msg1.c_str());
    attroff(COLOR_PAIR(constants::kColorError) | A_BOLD);

    mvprintw(y + 1, x2 > 0 ? x2 : 0, "%s", msg2.c_str());
    mvprintw(y + 2, x3 > 0 ? x3 : 0, "%s", msg3.c_str());

    refresh();
}

void Game::Run() {
    InitNcurses();
    running_ = true;

    // Start with menu state
    ChangeState(std::make_unique<MenuState>(this));

    auto last_update = std::chrono::steady_clock::now();
    const auto update_interval =
        std::chrono::milliseconds(constants::kRaceUpdateIntervalMs);  // Use race update interval for smoother rendering

    while (running_) {
        // Handle state transition
        if (next_state_) {
            if (current_state_) {
                current_state_->OnExit();
            }
            current_state_ = std::move(next_state_);
            current_state_->OnEnter();
        }

        UpdateTerminalSize();

        if (!IsTerminalSizeValid()) {
            DrawSizeWarning();
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            continue;
        }

        // Handle all available input
        int ch;
        while ((ch = getch()) != ERR) {
            if (current_state_) {
                current_state_->HandleInput(ch);
            }
        }

        // Update and render at regular intervals
        auto now = std::chrono::steady_clock::now();
        if (now - last_update >= update_interval) {
            if (current_state_) {
                current_state_->Update();
                current_state_->Render();
            }
            refresh();
            last_update = now;
        }

        // Small sleep to prevent CPU spinning
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}

void Game::ChangeState(std::unique_ptr<GameState> new_state) {
    next_state_ = std::move(new_state);
}

void Game::PushState(std::unique_ptr<GameState> state) {
    // For simplicity, just change state (could implement a stack if needed)
    ChangeState(std::move(state));
}

void Game::PopState() {
    // Return to menu
    ChangeState(std::make_unique<MenuState>(this));
}

void Game::RequestQuit() {
    running_ = false;
}

void Game::SetLanguage(const std::string& language_code) {
    language_adapter_ = CreateLanguageAdapter(language_code);
}

void Game::DrawBox(int y, int x, int height, int width, bool highlighted) {
    if (highlighted) {
        attron(COLOR_PAIR(constants::kColorTrackGreen));
    }

    // Draw corners
    mvaddch(y, x, ACS_ULCORNER);
    mvaddch(y, x + width - 1, ACS_URCORNER);
    mvaddch(y + height - 1, x, ACS_LLCORNER);
    mvaddch(y + height - 1, x + width - 1, ACS_LRCORNER);

    // Draw horizontal lines
    for (int i = 1; i < width - 1; ++i) {
        mvaddch(y, x + i, ACS_HLINE);
        mvaddch(y + height - 1, x + i, ACS_HLINE);
    }

    // Draw vertical lines
    for (int i = 1; i < height - 1; ++i) {
        mvaddch(y + i, x, ACS_VLINE);
        mvaddch(y + i, x + width - 1, ACS_VLINE);
    }

    if (highlighted) {
        attroff(COLOR_PAIR(constants::kColorTrackGreen));
    }
}

void Game::DrawCenteredText(int y, const std::string& text, int attr) {
    int x = (terminal_width_ - utils::GetDisplayWidth(text)) / 2;
    if (x < 0) x = 0;

    if (attr != A_NORMAL) {
        attron(attr);
    }
    mvprintw(y, x, "%s", text.c_str());
    if (attr != A_NORMAL) {
        attroff(attr);
    }
}

void Game::ClearScreen() {
    erase();  // Use erase() instead of clear() to reduce flickering
}

}  // namespace typeracer
