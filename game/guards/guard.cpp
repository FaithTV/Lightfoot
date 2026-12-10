#include "guard.hpp"
#include "game_parameters.hpp"
#include "graphics_cmps.hpp"
#include "alert_icon_cmp.hpp"
#include "detection_cmp.hpp"
#include "hearing_cmp.hpp"
#include "guard_states.hpp"
#include "vision_cmp.hpp"
#include <cmath>
#include "level_system.hpp"
#include "pathfinding_cmp.hpp"
#include "state_machine.hpp"
#include <sstream>

using param = Parameters;
using ls = LevelSystem;

std::vector<Guards::Orders> Guards::read_routes() {
  std::vector<Orders> routes;
  for (const std::string &line : ls::get_metadata()) {
    const std::string prefix = "route:";
    if (line.compare(0, prefix.size(), prefix) != 0)
      continue;
    Orders orders;
    std::istringstream words(line.substr(prefix.size()));
    std::string word;
    while (words >> word) {
      if (word.rfind("face=", 0) == 0) {
        // One direction, or several separated by commas ("face=down,up").
        orders.facings.clear();
        std::istringstream dirs(word.substr(5));
        std::string dir;
        const float pi = 3.14159265f;
        while (std::getline(dirs, dir, ',')) {
          if (dir == "right") orders.facings.push_back(0.f);
          else if (dir == "down") orders.facings.push_back(pi / 2.f);
          else if (dir == "left") orders.facings.push_back(pi);
          else if (dir == "up") orders.facings.push_back(-pi / 2.f);
          else throw std::string("Bad facing '") + word + "' in line: " + line;
        }
        if (orders.facings.empty())
          throw std::string("Bad facing '") + word + "' in line: " + line;
        continue;
      }
      if (word.size() != 1 || word[0] < 'A' || word[0] > 'Z')
        throw std::string("Bad waypoint '") + word + "' in line: " + line;
      orders.route.push_back(ls::get_label(word[0])); // throws if the label is missing
    }
    routes.push_back(orders);
  }
  return routes;
}

std::shared_ptr<Entity> Guards::create(Scene &scene, const sf::Vector2i &spawn, const Orders &orders,
                                       const std::shared_ptr<Entity> &thief) {
  const Route &route = orders.route;
  const float tile = ls::get_tile_size();
  auto guard = scene.make_entity();
  guard->set_position(ls::get_tile_centre(spawn));
  guard->set_rotation(orders.facings.front());

  // The triangle points along +x, so rotation 0 faces right (same as atan2).
  const float r = param::guard_size * tile;
  auto shape = guard->add_component<ShapeComponent>();
  shape->set_shape<sf::ConvexShape>(3);
  auto &tri = static_cast<sf::ConvexShape &>(shape->get_shape());
  tri.setPoint(0, {r, 0.f});
  tri.setPoint(1, {-0.7f * r, 0.75f * r});
  tri.setPoint(2, {-0.7f * r, -0.75f * r});
  tri.setFillColor(param::guard_patrol_colour);
  shape->centre_origin();

  // Legs: walks through tile centres and swings round corners rather than snapping.
  auto legs = guard->add_component<PathfindingComponent>(tile, param::guard_patrol_speed * tile,
                                                         ls::get_tile_centre({0, 0}));
  legs->set_turn_smoothing(param::guard_walk_turn_lerp, param::guard_walk_turn_speed);

  // Brain: the guard states (see guard_states.hpp for how they connect).
  auto brain = guard->add_component<StateMachineComponent>();
  auto patrol = std::make_shared<PatrolState>(route, orders.facings);
  brain->add_state("patrol", patrol);
  brain->add_state("suspicious", std::make_shared<SuspiciousState>());
  brain->add_state("investigate", std::make_shared<InvestigateState>());
  brain->add_state("search", std::make_shared<SearchState>());
  brain->add_state("chase", std::make_shared<ChaseState>());
  brain->add_state("return", std::make_shared<ReturnState>(route, spawn, patrol));

  // Senses: these update after the brain, which reads them next frame.
  guard->add_component<VisionComponent>(param::vision_range * tile,
                                        param::vision_fov_degrees * 3.14159265f / 180.f,
                                        param::vision_rays);
  guard->add_component<DetectionComponent>(thief);
  guard->add_component<HearingComponent>(); // filled in by Noise::process
  guard->add_component<AlertIconComponent>(); // the "?" / "!" above its head

  brain->change_state("patrol");
  return guard;
}
