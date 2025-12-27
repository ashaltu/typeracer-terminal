#ifndef TYPERACER_RACE_TRACK_HPP
#define TYPERACER_RACE_TRACK_HPP

#include <ncurses.h>
#include <string>
#include <vector>

#include "types.hpp"

namespace typeracer {

class RaceTrack {
 public:
    RaceTrack();
    ~RaceTrack() = default;

    // Set track dimensions and position
    void SetBounds(int y, int x, int width, int height);

    // Set racers to display
    void SetRacers(const std::vector<Racer>& racers);

    // Set speed unit for display (WPM or CPM)
    void SetSpeedUnit(const std::string& unit);

    // Set whether the track border should be highlighted (green)
    void SetHighlighted(bool highlighted);

    // Render the track and all racers
    void Render();

    // Get track height needed for a given number of racers
    static int GetRequiredHeight(int num_racers);

 private:
    // Render a single racer at their position
    void RenderRacer(const Racer& racer, int lane_y);

    // Get x position for a racer based on progress (right to left movement)
    int GetRacerX(double progress) const;

    int y_;
    int x_;
    int width_;
    int height_;
    bool highlighted_;

    std::vector<Racer> racers_;
    std::string speed_unit_;
};

}  // namespace typeracer

#endif  // TYPERACER_RACE_TRACK_HPP
