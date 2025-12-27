#ifndef TYPERACER_MENU_STATE_HPP
#define TYPERACER_MENU_STATE_HPP

#include <string>
#include <vector>

#include "game_state.hpp"
#include "types.hpp"

namespace typeracer {

class MenuState : public GameState {
 public:
    explicit MenuState(Game* game);
    ~MenuState() override = default;

    void OnEnter() override;
    void OnExit() override;
    bool HandleInput(int ch) override;
    void Update() override;
    void Render() override;

 private:
    void SelectPrevious();
    void SelectNext();
    void ActivateSelection();

    struct MenuItem {
        std::string label;
        MenuOption option;
    };

    std::vector<MenuItem> menu_items_;
    int selected_index_;
};

}  // namespace typeracer

#endif  // TYPERACER_MENU_STATE_HPP
