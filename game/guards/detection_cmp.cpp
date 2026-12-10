#include "detection_cmp.hpp"
#include "debug_overlay.hpp"
#include "game_parameters.hpp"
#include "graphics_cmps.hpp"
#include "level_system.hpp"
#include "sight.hpp"
#include "state_machine.hpp"
#include "thief_cmp.hpp"
#include "vision_cmp.hpp"
#include <algorithm>
#include <cmath>

using param = Parameters;

namespace {
sf::Color lerp(const sf::Color &a, const sf::Color &b, float t) {
  t = std::clamp(t, 0.f, 1.f);
  auto mix = [t](sf::Uint8 x, sf::Uint8 y) {
    return static_cast<sf::Uint8>(x + (y - x) * t);
  };
  return sf::Color(mix(a.r, b.r), mix(a.g, b.g), mix(a.b, b.b), mix(a.a, b.a));
}

// How much each way of moving speeds up the meter.
float movement_factor(const Entity &target) {
  auto move = target.get_component<ThiefMovementComponent>();
  if (!move)
    return 1.f;
  switch (move->get_mode()) {
  case ThiefMovementComponent::Mode::Idle: return param::detect_idle_factor;
  case ThiefMovementComponent::Mode::Sneak: return param::detect_sneak_factor;
  case ThiefMovementComponent::Mode::Walk: return param::detect_walk_factor;
  case ThiefMovementComponent::Mode::Sprint: return param::detect_sprint_factor;
  }
  return 1.f;
}
}

DetectionComponent::DetectionComponent(Entity *p, std::weak_ptr<Entity> target, float rate_multiplier,
                                       bool feels_touch)
    : Component(p), _target(std::move(target)), _rate_multiplier(rate_multiplier), _feels_touch(feels_touch) {}

void DetectionComponent::update(const float &dt) {
  auto target = _target.lock();
  auto vision = _parent->get_component<VisionComponent>();
  _sees_target = target && vision && vision->can_see(target->get_position());

  const bool was_seeing = _sees_target_before;
  _sees_target_before = _sees_target;
  if (_sees_target) {
    // Heading: the direction moved since an anchor point, re-measured every
    // heading_sample tiles (so frame rate doesn't matter). Standing still keeps the
    // old heading.
    const sf::Vector2f pos = target->get_position();
    if (!was_seeing)
      _heading_anchor = pos; // new sighting, don't measure across the gap
    const sf::Vector2f moved = pos - _heading_anchor;
    const float len = std::sqrt(moved.x * moved.x + moved.y * moved.y);
    if (len >= param::heading_sample * LevelSystem::get_tile_size()) {
      _last_heading = moved / len;
      _heading_anchor = pos;
    }
    _last_seen = pos;
    sf::Vector2f d = target->get_position() - _parent->get_position();
    float closeness = 1.f - std::sqrt(d.x * d.x + d.y * d.y) / vision->get_range(); // 1 when touching, 0 at the edge
    float distance_factor = param::detect_far_factor + (1.f - param::detect_far_factor) * closeness;
    // TODO: multiply by the light level here once lighting is in.
    const float boost = Debug::fast_detect ? param::debug_detect_boost : 1.f; // F2 in the debug overlay
    _level += param::detect_rate * _rate_multiplier * boost * distance_factor * movement_factor(*target) * dt;
  }

  // Bumping into a guard gives you away almost at once, whichever way it's facing.
  bool touched = false;
  if (target && _feels_touch) {
    const sf::Vector2f d = target->get_position() - _parent->get_position();
    touched = std::sqrt(d.x * d.x + d.y * d.y) < param::guard_touch_range * LevelSystem::get_tile_size();
    if (touched) {
      _level += param::guard_touch_detect_rate * dt;
      _last_seen = target->get_position();
    }
  }
  if (!_sees_target && !touched)
    _level -= param::detect_decay * dt;
  _level = std::clamp(_level, 0.f, 1.f);

  // Close-range tracking, so you can't circle round an alert guard.
  _senses_target = false;
  _turn_boost = 1.f;
  if (target && _level > 0.f) {
    const float range = param::guard_close_range * LevelSystem::get_tile_size();
    const sf::Vector2f d = target->get_position() - _parent->get_position();
    const float dist = std::sqrt(d.x * d.x + d.y * d.y);
    if (dist < range && Sight::clear(_parent->get_position(), target->get_position())) {
      _senses_target = true;
      _last_seen = target->get_position();
      _turn_boost = 1.f + (param::guard_close_turn_boost - 1.f) * (1.f - dist / range);
    }
  }

  // The guard and its cone go from calm yellow to alarmed red.
  auto brain = _parent->get_component<StateMachineComponent>();
  bool chasing = brain && brain->current_state() == "chase";
  float alarm = chasing ? 1.f : _level;
  if (auto shape = _parent->get_component<ShapeComponent>())
    shape->get_shape().setFillColor(lerp(param::guard_patrol_colour, param::guard_alert_colour, alarm));
  if (vision)
    vision->set_colour(lerp(param::cone_calm_colour, param::cone_alert_colour, alarm));
}
