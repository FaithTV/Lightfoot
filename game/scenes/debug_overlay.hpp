#pragma once
#include "ecm.hpp"
#include <SFML/Graphics.hpp>
#include <memory>
#include <vector>

// Testing helpers. Both stay on until you turn them off, even through retries.
namespace Debug {
  inline bool overlay = false;     // F1, shows what the AI is thinking
  inline bool fast_detect = false; // F2 (while the overlay is on), detection fills debug_detect_boost times faster
}

// Draws what the guards are thinking over the top of the level (F1). It only
// reads their components and never changes anything, so the AI doesn't depend
// on it. It shows:
//  - the rest of the path each guard is walking
//  - a cross where it last saw the thief, while it's alert
//  - a label with its state, detection % and how fed up it is with coins
// The sound waves and vision cones are already drawn by the game.
class DebugOverlay {
public:
  void load();
  // Handles F1 / F2 and redraws from the guards' (and cameras') current state.
  void update(const std::vector<std::shared_ptr<Entity>> &guards);
  void render();

private:
  sf::VertexArray _lines{sf::Lines};
  std::vector<sf::Text> _labels;
  sf::Text _banner;
};
