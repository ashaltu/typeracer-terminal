#include "race_track.hpp"

#include <algorithm>

#include "constants.hpp"
#include "utils.hpp"

namespace typeracer {

RaceTrack::RaceTrack()
    : y_(0), x_(0), width_(80), height_(7), highlighted_(false) {}

void RaceTrack::SetBounds(int y, int x, int width, int height) {
    y_ = y;
    x_ = x;
    width_ = width;
    height_ = height;
}

void RaceTrack::SetRacers(const std::vector<Racer>& racers) {
    racers_ = racers;
}

void RaceTrack::SetSpeedUnit(const std::string& unit) {
    speed_unit_ = unit;
}

void RaceTrack::SetHighlighted(bool highlighted) {
    highlighted_ = highlighted;
}

int RaceTrack::GetRequiredHeight(int num_racers) {
    // 2 for borders + 1 per racer
    return num_racers + 2;
}

int RaceTrack::GetRacerX(double progress) const {
    // Movement is from right to left
    // At progress 0, racer is at right side
    // At progress 1, racer is at the finish line (right after the checkered flag)

    // Reserve space for status text + checkered flag
    int finish_line_x = x_ + 17;  // Where checkered flag is
    int end_x = finish_line_x + 3;  // Right after checkered flag (flag is 2 chars wide)

    int start_x = x_ + width_ - constants::kTrackRightMargin - 3;  // Right side (start)

    // Ensure there's meaningful space to move
    if (end_x >= start_x) {
        start_x = end_x + 20;  // Minimum track length
    }

    // Linear interpolation from start to end based on progress
    double position = start_x - (progress * (start_x - end_x));

    // Clamp to ensure vehicle doesn't go past the finish line
    if (position < end_x) {
        position = end_x;
    }

    return static_cast<int>(position);
}

void RaceTrack::RenderRacer(const Racer& racer, int lane_y) {
    int racer_x = GetRacerX(racer.progress);

    // Draw the vehicle emoji
    mvprintw(lane_y, racer_x, "%s", racer.emoji.c_str());

    // Draw the name trailing behind (to the right of the emoji since moving left)
    std::string name_display;
    if (racer.is_player) {
        attron(COLOR_PAIR(constants::kColorHighlight) | A_BOLD);
        name_display = " YOU";
    } else {
        name_display = " " + racer.name;
    }

    int name_x = racer_x + utils::GetDisplayWidth(racer.emoji);
    if (name_x + static_cast<int>(name_display.length()) < x_ + width_ - 1) {
        mvprintw(lane_y, name_x, "%s", name_display.c_str());
    }

    if (racer.is_player) {
        attroff(COLOR_PAIR(constants::kColorHighlight) | A_BOLD);
    }

    // Draw speed or position at the finish line (left side)
    std::string status;
    int status_x = x_ + 2;

    if (racer.finished) {
        status = utils::GetOrdinalSuffix(racer.position) + " place!";
        if (racer.position == 1) {
            attron(COLOR_PAIR(constants::kColorSuccess) | A_BOLD);
        } else if (racer.position <= 3) {
            attron(COLOR_PAIR(constants::kColorHighlight));
        }
    } else {
        // Show current speed
        int speed_int = static_cast<int>(racer.speed);
        status = std::to_string(speed_int) + " " + speed_unit_;
    }

    // Clear the status area first
    for (int i = 0; i < 15 && status_x + i < x_ + width_ - 1; ++i) {
        mvaddch(lane_y, status_x + i, ' ');
    }
    mvprintw(lane_y, status_x, "%s", status.c_str());

    if (racer.finished) {
        if (racer.position == 1) {
            attroff(COLOR_PAIR(constants::kColorSuccess) | A_BOLD);
        } else if (racer.position <= 3) {
            attroff(COLOR_PAIR(constants::kColorHighlight));
        }
    }
}

void RaceTrack::Render() {
    // Draw box border
    if (highlighted_) {
        attron(COLOR_PAIR(constants::kColorTrackGreen));
    }

    // Draw corners
    mvaddch(y_, x_, ACS_ULCORNER);
    mvaddch(y_, x_ + width_ - 1, ACS_URCORNER);
    mvaddch(y_ + height_ - 1, x_, ACS_LLCORNER);
    mvaddch(y_ + height_ - 1, x_ + width_ - 1, ACS_LRCORNER);

    // Draw horizontal lines
    for (int i = 1; i < width_ - 1; ++i) {
        mvaddch(y_, x_ + i, ACS_HLINE);
        mvaddch(y_ + height_ - 1, x_ + i, ACS_HLINE);
    }

    // Draw vertical lines
    for (int i = 1; i < height_ - 1; ++i) {
        mvaddch(y_ + i, x_, ACS_VLINE);
        mvaddch(y_ + i, x_ + width_ - 1, ACS_VLINE);
    }

    if (highlighted_) {
        attroff(COLOR_PAIR(constants::kColorTrackGreen));
    }

    // Clear inside of box
    for (int row = 1; row < height_ - 1; ++row) {
        for (int col = 1; col < width_ - 1; ++col) {
            mvaddch(y_ + row, x_ + col, ' ');
        }
    }

    // Draw checkered flag finish line (one per lane, as a vertical column)
    // Position it after the status area
    int finish_x = x_ + 17;  // After status text area
    for (int i = 1; i < height_ - 1; ++i) {
        mvprintw(y_ + i, finish_x, "\xF0\x9F\x8F\x81");  // Checkered flag emoji
    }

    // Draw each racer in their lane
    for (size_t i = 0; i < racers_.size() && i < static_cast<size_t>(height_ - 2); ++i) {
        int lane_y = y_ + 1 + static_cast<int>(i);
        RenderRacer(racers_[i], lane_y);
    }
}

}  // namespace typeracer
