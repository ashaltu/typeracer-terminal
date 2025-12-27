#ifndef TYPERACER_STATS_STATE_HPP
#define TYPERACER_STATS_STATE_HPP

#include <string>
#include <vector>

#include "game_state.hpp"
#include "types.hpp"

namespace typeracer {

class StatsState : public GameState {
 public:
    explicit StatsState(Game* game);
    ~StatsState() override = default;

    void OnEnter() override;
    void OnExit() override;
    bool HandleInput(int ch) override;
    void Update() override;
    void Render() override;

 private:
    enum class View {
        kOverview,      // Average stats + menu to select race history
        kRaceHistory,   // Paginated list of past races
        kRaceDetail     // Detail view of a single race with replay option
    };

    void RenderOverview();
    void RenderRaceHistory();
    void RenderRaceDetail();

    void SelectPrevious();
    void SelectNext();
    void ActivateSelection();
    void GoBack();
    void NextPage();
    void PreviousPage();

    View current_view_;
    int selected_index_;
    int current_page_;

    // Cached race results for history view
    std::vector<RaceResult> page_results_;

    // Selected race for detail view
    const RaceResult* selected_race_;
};

}  // namespace typeracer

#endif  // TYPERACER_STATS_STATE_HPP
