#pragma once
#include <SFML/System/Vector2.hpp>

// Line of sight against the tile grid (LevelSystem::is_solid), in screen space.
// Stepping through the grid cell by cell (DDA) is exact for tile walls and
// doesn't need the physics engine, and closed doors block it just by being solid.
namespace Sight {
  // Goes from `from` towards `to` and returns the first point where it hits a
  // solid tile, or `to` if nothing's in the way.
  sf::Vector2f cast(const sf::Vector2f &from, const sf::Vector2f &to);

  // True if there's nothing solid between the two points.
  bool clear(const sf::Vector2f &from, const sf::Vector2f &to);

  // True if something `radius` wide could move in a straight line from `from` to
  // `to` without touching a solid tile. It checks the centre line and both edges.
  // Used for path smoothing.
  bool clear_wide(const sf::Vector2f &from, const sf::Vector2f &to, float radius);
}
