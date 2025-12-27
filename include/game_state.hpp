#ifndef TYPERACER_GAME_STATE_HPP
#define TYPERACER_GAME_STATE_HPP

#include <ncurses.h>

namespace typeracer {

// Forward declaration
class Game;

// Abstract base class for game states
class GameState {
 public:
    explicit GameState(Game* game) : game_(game) {}
    virtual ~GameState() = default;

    // Called when entering this state
    virtual void OnEnter() = 0;

    // Called when leaving this state
    virtual void OnExit() = 0;

    // Handle input, return true if input was consumed
    virtual bool HandleInput(int ch) = 0;

    // Update state logic
    virtual void Update() = 0;

    // Render the state
    virtual void Render() = 0;

 protected:
    Game* game_;
};

}  // namespace typeracer

#endif  // TYPERACER_GAME_STATE_HPP
