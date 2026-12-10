#pragma once

#include <functional>
#include <vector>
#include <SFML/System/Vector2.hpp>

namespace a_star {

// Returns true if you can't walk on the cell at this grid coordinate.
using BlockedFn = std::function<bool(const sf::Vector2i &)>;

// A* on a width x height grid.
// It's 4-directional unless you pass diagonal = true, which adds diagonal moves
// (cost ~1.41) but never cuts corners: a diagonal step is only allowed if both
// cells it squeezes between are open, so paths don't clip the edges of walls.
// The path you get back leaves out start and includes finish. It's empty if
// there's no path, or if start == finish.
//
// Example with the tile level loader:
//   auto path = a_star::path_find(start, goal,
//       {LevelSystem::get_width(), LevelSystem::get_height()},
//       [](const sf::Vector2i &p) { return LevelSystem::get_tile(p) == LevelSystem::WALL; },
//       true);
std::vector<sf::Vector2i> path_find(sf::Vector2i start, sf::Vector2i finish,
                                    sf::Vector2i grid_size, const BlockedFn &is_blocked,
                                    bool diagonal = false);

} // namespace a_star
