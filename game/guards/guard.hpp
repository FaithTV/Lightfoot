#pragma once
#include "game_system.hpp"
#include <SFML/System/Vector2.hpp>
#include <memory>
#include <vector>

namespace Guards {
  using Route = std::vector<sf::Vector2i>;

  // What a guard does: walk a route, or if it has no waypoints, stand at its post
  // looking towards `facings` (radians, 0 = right, same as entity rotation). With
  // more than one it turns to the next every guard_sentry_turn_interval seconds.
  struct Orders {
    Route route;
    std::vector<float> facings{0.f};
  };

  // Reads each guard's orders from the level file, in order. A line looks like
  //   route: A B C D
  //   route: face=up
  //   route: face=down,up
  // with labelled waypoints ('A'-'Z' tiles) and/or face=up|down|left|right (which
  // way a guard with no waypoints faces, right by default). Several directions,
  // separated by commas, make a sentry that keeps turning between them. The first line goes to
  // the first guard tile reading left to right, top to bottom, and so on. A guard
  // with no line just stands there facing right. Throws a std::string for a
  // waypoint or facing it doesn't recognise.
  std::vector<Orders> read_routes();

  // Makes a guard: a triangle that faces where it's going, A* legs, a vision cone,
  // a detection meter watching `thief`, and a state machine that starts on
  // "patrol". It spawns in the middle of `spawn`.
  std::shared_ptr<Entity> create(Scene &scene, const sf::Vector2i &spawn, const Orders &orders,
                                 const std::shared_ptr<Entity> &thief);
}
