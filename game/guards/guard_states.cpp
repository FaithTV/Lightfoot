#include "guard_states.hpp"
#include "astar.hpp"
#include "detection_cmp.hpp"
#include "hearing_cmp.hpp"
#include "game_parameters.hpp"
#include "level_system.hpp"
#include "noise.hpp"
#include "pathfinding_cmp.hpp"
#include "sight.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

using param = Parameters;
using ls = LevelSystem;

std::vector<sf::Vector2i> smooth_path(const sf::Vector2f &from, const std::vector<sf::Vector2i> &path,
                                      float radius) {
  // String pulling: from where we are, jump to the furthest cell on the path we
  // can reach in a straight line without hitting a wall, then do the same again
  // from there. The legs walk straight between the cells we keep, so the guard
  // moves at any angle instead of in grid steps.
  std::vector<sf::Vector2i> smoothed;
  sf::Vector2f anchor = from;
  size_t i = 0;
  while (i < path.size()) {
    size_t furthest = i; // the next cell is always reachable, A* made sure of that
    for (size_t j = path.size(); j-- > i + 1;) {
      if (Sight::clear_wide(anchor, ls::get_tile_centre(path[j]), radius)) {
        furthest = j;
        break;
      }
    }
    smoothed.push_back(path[furthest]);
    anchor = ls::get_tile_centre(path[furthest]);
    i = furthest + 1;
  }
  return smoothed;
}

bool guard_path_to(Entity *owner, const sf::Vector2i &cell) {
  auto legs = owner->get_component<PathfindingComponent>();
  if (!legs)
    return false;
  sf::Vector2i start = ls::get_tile_coord(owner->get_position());
  auto path = a_star::path_find(start, cell, {ls::get_width(), ls::get_height()},
                                [](const sf::Vector2i &p) { return ls::is_wall(p); },
                                true); // 8 directions, no corner cutting. Doors don't block, guards open them
  path = smooth_path(owner->get_position(), path, param::guard_body_radius * ls::get_tile_size());
  legs->set_path(path); // an empty path means we're already there (or can't get there), so the legs stop
  return !path.empty() || start == cell;
}

namespace {
void set_speed(Entity *owner, float tiles_per_second) {
  if (auto legs = owner->get_component<PathfindingComponent>())
    legs->set_speed(tiles_per_second * ls::get_tile_size());
}

void change_state(Entity *owner, const std::string &name) {
  if (auto brain = owner->get_component<StateMachineComponent>())
    brain->change_state(name);
}

void stop(Entity *owner) {
  if (auto legs = owner->get_component<PathfindingComponent>())
    legs->set_path({});
}

bool heard_something(Entity *owner) {
  auto ears = owner->get_component<HearingComponent>();
  return ears && ears->has_heard();
}

// The checks every state except chase does first (sight wins over hearing).
// Returns true if it switched state.
bool react_to_senses(Entity *owner) {
  auto detection = owner->get_component<DetectionComponent>();
  if (detection && detection->is_full()) {
    change_state(owner, "chase");
    return true;
  }
  if (detection && detection->sees_target()) {
    change_state(owner, "suspicious");
    return true;
  }
  if (heard_something(owner)) {
    change_state(owner, "investigate");
    return true;
  }
  return false;
}

// Look left and right around `heading` (a sine wave, turned through turn_towards).
void look_around(Entity *owner, float heading, float time, float dt) {
  const float angle = heading + param::guard_look_sweep *
                                    std::sin(6.28318531f * time / (2.f * param::guard_look_period));
  turn_towards(owner, owner->get_position() + sf::Vector2f(std::cos(angle), std::sin(angle)), dt);
}

}

bool turn_towards(Entity *owner, const sf::Vector2f &point, float dt, float boost) {
  const sf::Vector2f d = point - owner->get_position();
  if (d.x * d.x + d.y * d.y < 1e-6f)
    return true;
  const float two_pi = 6.28318531f;
  float diff = std::remainder(std::atan2(d.y, d.x) - owner->get_rotation(), two_pi);
  // Eased so a big turn starts quickly and slows as it lines up (exponential, so
  // it's the same at any frame rate), but never faster than guard_turn_speed.
  float step = diff * (1.f - std::exp(-param::guard_turn_lerp * boost * dt));
  const float cap = param::guard_turn_speed * boost * dt;
  step = std::clamp(step, -cap, cap);
  owner->set_rotation(owner->get_rotation() + step);
  return std::abs(diff - step) < 0.02f; // close enough, about a degree
}

// ---------------- Patrol ----------------

PatrolState::PatrolState(std::vector<sf::Vector2i> route, std::vector<float> facings)
    : _route(std::move(route)), _facings(std::move(facings)), _turn_timer(param::guard_sentry_turn_interval) {
  if (_facings.empty())
    _facings.push_back(0.f);
}

void PatrolState::go_to(Entity *owner, const sf::Vector2i &cell) {
  _waiting = false;
  guard_path_to(owner, cell);
}

void PatrolState::enter(Entity *owner) {
  set_speed(owner, param::guard_patrol_speed);
  if (!_route.empty())
    go_to(owner, _route[_index]);
  else
    guard_path_to(owner, ls::get_tile_coord(owner->get_position())); // stop
}

void PatrolState::execute(Entity *owner, const float &dt) {
  auto detection = owner->get_component<DetectionComponent>();
  if (detection && detection->is_full()) {
    change_state(owner, "chase");
    return;
  }
  if (detection && detection->sees_target()) {
    change_state(owner, "suspicious"); // something in the cone, stop and have a look
    return;
  }
  if (heard_something(owner)) {
    change_state(owner, "investigate"); // "what was that?"
    return;
  }

  if (_route.empty()) {
    // No route: stand guard, and turn back to face the right way (after checking
    // out a noise, say).
    // A sentry with several facings keeps turning between them.
    if (_facings.size() > 1) {
      _turn_timer -= dt;
      if (_turn_timer <= 0.f) {
        _turn_timer = param::guard_sentry_turn_interval;
        _facing = (_facing + 1) % _facings.size();
      }
    }
    const float facing = _facings[_facing];
    turn_towards(owner, owner->get_position() + sf::Vector2f(std::cos(facing), std::sin(facing)), dt);
    return;
  }
  auto legs = owner->get_component<PathfindingComponent>();
  if (!legs || !legs->is_finished())
    return; // still walking

  if (!_waiting) {
    // Got there, wait a moment before moving on.
    _waiting = true;
    _wait_timer = param::guard_waypoint_wait;
    return;
  }
  _wait_timer -= dt;
  if (_wait_timer <= 0.f) {
    _index = (_index + 1) % _route.size();
    go_to(owner, _route[_index]);
  }
}

// ---------------- Suspicious ----------------

void SuspiciousState::enter(Entity *owner) {
  stop(owner);
  set_speed(owner, param::guard_peek_speed);
  _calm_timer = param::guard_suspicious_linger;
  _had_sight = true;
  _peeking = false;
}

void SuspiciousState::execute(Entity *owner, const float &dt) {
  auto detection = owner->get_component<DetectionComponent>();
  if (!detection) {
    change_state(owner, "patrol");
    return;
  }
  if (detection->is_full()) {
    change_state(owner, "chase");
    return;
  }

  auto legs = owner->get_component<PathfindingComponent>();
  const bool knows = detection->knows_position();

  // They just ducked out of sight: take a careful step towards where they went.
  if (_had_sight && !knows) {
    const sf::Vector2f from = owner->get_position();
    sf::Vector2f d = detection->get_last_seen() - from;
    const float dist = std::sqrt(d.x * d.x + d.y * d.y);
    const float step = std::min(dist, param::guard_peek_distance * ls::get_tile_size());
    if (dist > 1e-3f) {
      const sf::Vector2i cell = ls::get_tile_coord(from + d / dist * step);
      _peeking = cell != ls::get_tile_coord(from) && !ls::is_wall(cell) && guard_path_to(owner, cell);
    }
  }
  _had_sight = knows;
  if (knows && _peeking) { // there they are again: stop and look
    stop(owner);
    _peeking = false;
  }
  if (_peeking && legs && legs->is_finished())
    _peeking = false;

  // Keep looking at where the thief was seen (the legs do the turning while it
  // steps forward). Turning keeps them in the cone, so standing still in front
  // of a suspicious guard fills the meter. It turns faster while it can actually
  // see you, and up close it follows you even outside the cone.
  if (!_peeking) {
    const float boost = detection->turn_boost() * (detection->sees_target() ? param::guard_spotted_turn_boost : 1.f);
    turn_towards(owner, detection->get_last_seen(), dt, boost);
  }

  if (knows) {
    _calm_timer = param::guard_suspicious_linger;
    if (auto ears = owner->get_component<HearingComponent>())
      ears->forget(); // what it can see beats what it heard
  } else if (heard_something(owner)) {
    change_state(owner, "investigate");
  } else if (!_peeking) { // the wait starts once it's had its look
    _calm_timer -= dt;
    if (_calm_timer <= 0.f)
      change_state(owner, "return"); // "must have been nothing"
  }
}

// ---------------- Investigate ----------------

void InvestigateState::head_for(Entity *owner, const HearingComponent::Heard &noise) {
  _target = noise.where;
  _kind = noise.kind;
  _looking = false;
  // Answering someone's shout: run, and keep running even if a newer noise
  // changes where it's going.
  _urgent = _urgent || noise.kind == NoiseKind::Alert;
  set_speed(owner, _urgent ? param::guard_chase_speed : param::guard_patrol_speed);
  guard_path_to(owner, ls::get_tile_coord(noise.where));
}

void InvestigateState::enter(Entity *owner) {
  _urgent = false;
  if (auto ears = owner->get_component<HearingComponent>())
    head_for(owner, ears->take());
}

void InvestigateState::execute(Entity *owner, const float &dt) {
  auto detection = owner->get_component<DetectionComponent>();
  if (detection && detection->is_full()) {
    change_state(owner, "chase");
    return;
  }
  if (detection && detection->sees_target()) {
    change_state(owner, "suspicious");
    return;
  }
  auto ears = owner->get_component<HearingComponent>();
  if (ears && ears->has_heard()) {
    head_for(owner, ears->take()); // a newer noise, go there instead
    return;
  }

  auto legs = owner->get_component<PathfindingComponent>();
  if (!_looking) {
    if (legs && !legs->is_finished())
      return; // still walking over
    // Got there (or can't get any closer): face the spot, then look around.
    if (!turn_towards(owner, _target, dt) &&
        std::hypot(_target.x - owner->get_position().x, _target.y - owner->get_position().y) >
            0.5f * ls::get_tile_size())
      return;
    _looking = true;
    _look_timer = 0.f;
    _look_heading = owner->get_rotation();
    return;
  }

  // Look left and right around the way it was facing when it got here.
  _look_timer += dt;
  look_around(owner, _look_heading, _look_timer, dt);
  if (_look_timer >= param::guard_investigate_look) {
    // Wasted trip, so the guard gets a bit more fed up with this kind of noise
    // (only coins actually count).
    if (auto ears = owner->get_component<HearingComponent>())
      ears->tire(_kind);
    change_state(owner, "return"); // "must have been nothing"
  }
}

// ---------------- Chase ----------------

void ChaseState::enter(Entity *owner) {
  set_speed(owner, param::guard_chase_speed);
  _repath_timer = 0.f; // plan a path straight away
  _unseen_timer = 0.f;
  _shout_timer = 0.f;  // shout straight away
  _had_sight = true;
  if (auto detection = owner->get_component<DetectionComponent>())
    _target = detection->get_last_seen();
}

namespace {
// Where a thief who just vanished was probably going: guard_chase_predict tiles
// on from where they were last seen, the way they were heading, stopping short
// of any wall in the way.
sf::Vector2f predict_escape(const DetectionComponent &detection) {
  const float tile = ls::get_tile_size();
  const sf::Vector2f seen = detection.get_last_seen();
  const sf::Vector2f heading = detection.get_last_heading();
  if (heading.x * heading.x + heading.y * heading.y < 0.25f)
    return seen; // no idea which way they went
  const sf::Vector2f ahead = seen + heading * (param::guard_chase_predict * tile);
  sf::Vector2f end = Sight::cast(seen, ahead);
  const sf::Vector2f gap = end - seen;
  const float len = std::sqrt(gap.x * gap.x + gap.y * gap.y);
  if (len < 0.5f * tile)
    return seen;
  end -= heading * std::min(0.5f * tile, len); // stay out of the wall
  return ls::is_wall(ls::get_tile_coord(end)) ? seen : end;
}
}

void ChaseState::execute(Entity *owner, const float &dt) {
  if (auto ears = owner->get_component<HearingComponent>())
    ears->forget(); // too busy chasing to care about noises
  auto detection = owner->get_component<DetectionComponent>();
  if (!detection) {
    change_state(owner, "return");
    return;
  }

  // Lost them? Either out of sight for a moment once it's reached the last known
  // spot (nothing left to run at), or out of sight for ages anywhere.
  auto legs = owner->get_component<PathfindingComponent>();
  _unseen_timer = detection->knows_position() ? 0.f : _unseen_timer + dt;

  // Up close the legs turn faster too, so you can't circle round a chasing guard.
  if (legs)
    legs->set_turn_smoothing(param::guard_walk_turn_lerp * detection->turn_boost(),
                             param::guard_walk_turn_speed * detection->turn_boost());
  const bool at_last_known = legs && legs->is_finished();
  if ((at_last_known && _unseen_timer >= param::guard_lose_sight_time) ||
      _unseen_timer >= param::guard_chase_give_up) {
    change_state(owner, "search");
    return;
  }

  // Call nearby guards over to where the thief is. Only while it can actually see
  // them, so it never sends people to old positions.
  _shout_timer -= dt;
  if (_shout_timer <= 0.f && detection->knows_position()) {
    _shout_timer = param::guard_alert_interval;
    Noise::emit_alert(owner, detection->get_last_seen(), param::guard_alert_noise);
  }

  // Run at the thief while it can see them. The moment they vanish, aim for where
  // they were heading instead of where they were, so ducking round a corner
  // doesn't shake it off straight away.
  const bool knows = detection->knows_position();
  if (knows) {
    _target = detection->get_last_seen();
  } else if (_had_sight) {
    _target = predict_escape(*detection);
    _repath_timer = 0.f; // re-plan now
  }
  _had_sight = knows;

  // While it can see the thief and nothing's in the way (keeping its body clear of
  // walls and closed doors), it runs straight at them instead of following tile
  // centres. The path is only for getting round things.
  const float tile = ls::get_tile_size();
  if (knows && Sight::clear_wide(owner->get_position(), _target, param::guard_body_radius * tile)) {
    stop(owner);
    _repath_timer = 0.f; // plan a path the moment the straight line is blocked
    const sf::Vector2f d = _target - owner->get_position();
    const float dist = std::sqrt(d.x * d.x + d.y * d.y);
    if (dist > 1e-3f) {
      const float step = std::min(dist, param::guard_chase_speed * tile * dt);
      owner->set_position(owner->get_position() + d / dist * step);
      turn_towards(owner, _target, dt, detection->turn_boost() * param::guard_spotted_turn_boost);
    }
    return;
  }

  _repath_timer -= dt;
  if (_repath_timer <= 0.f) {
    _repath_timer = param::guard_repath_interval;
    guard_path_to(owner, ls::get_tile_coord(_target));
  }
}

void ChaseState::exit(Entity *owner) {
  if (auto legs = owner->get_component<PathfindingComponent>())
    legs->set_turn_smoothing(param::guard_walk_turn_lerp, param::guard_walk_turn_speed);
}

// ---------------- Search ----------------

void SearchState::enter(Entity *owner) {
  stop(owner);
  _turned = 0.f;
  // Spin whichever way gets it facing the thief's heading sooner.
  _direction = 1.f;
  if (auto detection = owner->get_component<DetectionComponent>()) {
    const sf::Vector2f h = detection->get_last_heading();
    if (h.x != 0.f || h.y != 0.f) {
      const float diff = std::remainder(std::atan2(h.y, h.x) - owner->get_rotation(), 6.28318531f);
      _direction = diff >= 0.f ? 1.f : -1.f;
    }
  }
}

void SearchState::execute(Entity *owner, const float &dt) {
  if (react_to_senses(owner))
    return;
  // Spin using turn_towards (aiming a quarter turn ahead keeps it at full speed),
  // so all turning still goes through the same easing and speed cap.
  const float before = owner->get_rotation();
  const float ahead = before + _direction * 1.5707963f;
  turn_towards(owner, owner->get_position() + sf::Vector2f(std::cos(ahead), std::sin(ahead)), dt,
               param::guard_search_spin_speed / param::guard_turn_speed);
  _turned += std::abs(std::remainder(owner->get_rotation() - before, 6.28318531f));
  if (_turned >= param::guard_search_turns * 6.28318531f)
    change_state(owner, "return"); // nobody here
}

// ---------------- Return ----------------

ReturnState::ReturnState(std::vector<sf::Vector2i> route, sf::Vector2i post, std::shared_ptr<PatrolState> patrol)
    : _route(std::move(route)), _post(post), _patrol(std::move(patrol)) {}

void ReturnState::enter(Entity *owner) {
  set_speed(owner, param::guard_patrol_speed);
  if (_route.empty()) {
    guard_path_to(owner, _post); // a stationary guard goes back to its post
    return;
  }
  // Closest waypoint by walking distance (A* path length), so one just behind a
  // wall doesn't beat one that's actually down the corridor.
  const sf::Vector2i here = ls::get_tile_coord(owner->get_position());
  size_t best = 0;
  size_t best_len = std::numeric_limits<size_t>::max();
  for (size_t i = 0; i < _route.size(); ++i) {
    auto path = a_star::path_find(here, _route[i], {ls::get_width(), ls::get_height()},
                                  [](const sf::Vector2i &p) { return ls::is_wall(p); }, true);
    const size_t len = (here == _route[i]) ? 0 : (path.empty() ? std::numeric_limits<size_t>::max() : path.size());
    if (len < best_len) {
      best_len = len;
      best = i;
    }
  }
  if (_patrol)
    _patrol->set_index(best);
  guard_path_to(owner, _route[best]);
}

void ReturnState::execute(Entity *owner, const float &) {
  if (react_to_senses(owner))
    return;
  auto legs = owner->get_component<PathfindingComponent>();
  if (!legs || legs->is_finished())
    change_state(owner, "patrol"); // back on the route
}
