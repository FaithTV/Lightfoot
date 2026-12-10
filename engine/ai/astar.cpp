#include "astar.hpp"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <limits>
#include <queue>

namespace {
// Integer costs: 10 for a straight step, 14 for a diagonal (about 10 * sqrt(2)).
constexpr int straight_cost = 10;
constexpr int diagonal_cost = 14;

struct OpenNode {
  int f;      // g + heuristic
  int g;      // cost so far
  int index;  // y * width + x
  // priority_queue puts the biggest first, so flip it to get the lowest f out first.
  bool operator<(const OpenNode &o) const { return f > o.f; }
};

int manhattan(const sf::Vector2i &a, const sf::Vector2i &b) {
  return straight_cost * (std::abs(a.x - b.x) + std::abs(a.y - b.y));
}

// Exact distance on an 8-way grid with these costs (never overestimates).
int octile(const sf::Vector2i &a, const sf::Vector2i &b) {
  int dx = std::abs(a.x - b.x), dy = std::abs(a.y - b.y);
  return straight_cost * std::max(dx, dy) + (diagonal_cost - straight_cost) * std::min(dx, dy);
}
}

std::vector<sf::Vector2i> a_star::path_find(sf::Vector2i start, sf::Vector2i finish,
                                            sf::Vector2i grid_size, const BlockedFn &is_blocked,
                                            bool diagonal) {
  const int w = grid_size.x, h = grid_size.y;
  auto in_bounds = [&](const sf::Vector2i &p) {
    return p.x >= 0 && p.y >= 0 && p.x < w && p.y < h;
  };
  if (w <= 0 || h <= 0 || !in_bounds(start) || !in_bounds(finish) ||
      start == finish || is_blocked(finish))
    return {};

  static const std::array<sf::Vector2i, 8> directions = {
      sf::Vector2i(1, 0), sf::Vector2i(0, 1), sf::Vector2i(-1, 0), sf::Vector2i(0, -1),
      sf::Vector2i(1, 1), sf::Vector2i(-1, 1), sf::Vector2i(-1, -1), sf::Vector2i(1, -1)};
  const size_t direction_count = diagonal ? 8 : 4;
  auto heuristic = [&](const sf::Vector2i &p) {
    return diagonal ? octile(p, finish) : manhattan(p, finish);
  };
  auto walkable = [&](const sf::Vector2i &p) { return in_bounds(p) && !is_blocked(p); };

  const int n = w * h;
  auto idx = [w](const sf::Vector2i &p) { return p.y * w + p.x; };
  auto pos = [w](int i) { return sf::Vector2i(i % w, i / w); };

  std::vector<int> g_cost(n, std::numeric_limits<int>::max());
  std::vector<int> came_from(n, -1);
  std::vector<bool> closed(n, false);
  std::priority_queue<OpenNode> open;

  g_cost[idx(start)] = 0;
  open.push({heuristic(start), 0, idx(start)});

  while (!open.empty()) {
    OpenNode cur = open.top();
    open.pop();
    if (closed[cur.index] || cur.g > g_cost[cur.index])
      continue; // old entry, we found a cheaper way here since
    closed[cur.index] = true;

    sf::Vector2i p = pos(cur.index);
    if (p == finish) {
      std::vector<sf::Vector2i> path;
      for (int i = cur.index; i != idx(start); i = came_from[i])
        path.push_back(pos(i));
      std::reverse(path.begin(), path.end());
      return path;
    }

    for (size_t d = 0; d < direction_count; ++d) {
      const sf::Vector2i &dir = directions[d];
      sf::Vector2i next = p + dir;
      if (!walkable(next))
        continue;
      const bool is_diagonal = dir.x != 0 && dir.y != 0;
      // No cutting corners: both cells beside a diagonal step have to be open.
      if (is_diagonal && (!walkable({p.x + dir.x, p.y}) || !walkable({p.x, p.y + dir.y})))
        continue;
      int ni = idx(next);
      if (closed[ni])
        continue;
      int g = cur.g + (is_diagonal ? diagonal_cost : straight_cost);
      if (g < g_cost[ni]) {
        g_cost[ni] = g;
        came_from[ni] = cur.index;
        open.push({g + heuristic(next), g, ni});
      }
    }
  }
  return {};
}
