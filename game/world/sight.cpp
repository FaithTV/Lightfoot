#include "sight.hpp"
#include "level_system.hpp"
#include <cmath>
#include <limits>

using ls = LevelSystem;

sf::Vector2f Sight::cast(const sf::Vector2f &from, const sf::Vector2f &to) {
  const float tile = ls::get_tile_size();
  const sf::Vector2f offset = ls::get_offset();
  // Work in tiles: cell (x, y) covers [x, x+1) x [y, y+1).
  const sf::Vector2f a = (from - offset) / tile;
  const sf::Vector2f b = (to - offset) / tile;
  const sf::Vector2f d = b - a;

  int x = static_cast<int>(std::floor(a.x));
  int y = static_cast<int>(std::floor(a.y));
  if (ls::is_solid({x, y}))
    return from;

  const float inf = std::numeric_limits<float>::infinity();
  const int step_x = d.x > 0.f ? 1 : (d.x < 0.f ? -1 : 0);
  const int step_y = d.y > 0.f ? 1 : (d.y < 0.f ? -1 : 0);
  // t is how far along from `from` to `to` we are (0..1).
  const float t_delta_x = step_x != 0 ? std::abs(1.f / d.x) : inf;
  const float t_delta_y = step_y != 0 ? std::abs(1.f / d.y) : inf;
  float t_max_x = step_x > 0 ? (x + 1 - a.x) * t_delta_x : (step_x < 0 ? (a.x - x) * t_delta_x : inf);
  float t_max_y = step_y > 0 ? (y + 1 - a.y) * t_delta_y : (step_y < 0 ? (a.y - y) * t_delta_y : inf);

  while (true) {
    float t;
    if (t_max_x < t_max_y) {
      t = t_max_x;
      t_max_x += t_delta_x;
      x += step_x;
    } else {
      t = t_max_y;
      t_max_y += t_delta_y;
      y += step_y;
    }
    if (t > 1.f)
      return to;
    if (ls::is_solid({x, y}))
      return from + (to - from) * t;
  }
}

bool Sight::clear(const sf::Vector2f &from, const sf::Vector2f &to) {
  sf::Vector2f hit = cast(from, to);
  sf::Vector2f diff = hit - to;
  return diff.x * diff.x + diff.y * diff.y < 1e-4f;
}

bool Sight::clear_wide(const sf::Vector2f &from, const sf::Vector2f &to, float radius) {
  if (!clear(from, to))
    return false;
  sf::Vector2f d = to - from;
  float len = std::sqrt(d.x * d.x + d.y * d.y);
  if (len < 1e-4f)
    return true;
  // Sideways offset for the two edge lines.
  sf::Vector2f side(-d.y / len * radius, d.x / len * radius);
  return clear(from + side, to + side) && clear(from - side, to - side);
}
