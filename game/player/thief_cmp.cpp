#include "thief_cmp.hpp"
#include "controls.hpp"
#include "game_parameters.hpp"
#include "physics_cmp.hpp"
#include <cmath>

using param = Parameters;

ThiefMovementComponent::ThiefMovementComponent(Entity *p, float tile_size)
    : Component(p), _tile_size(tile_size) {}

void ThiefMovementComponent::update(const float &) {
  auto body = _parent->get_component<PhysicsComponent>();
  if (!body)
    return;

  sf::Vector2f dir = Controls::move_vector();
  float speed = 0.f;
  if (dir.x == 0.f && dir.y == 0.f) {
    _mode = Mode::Idle;
  } else if (Controls::down(Action::Sneak)) {
    _mode = Mode::Sneak;
    speed = param::sneak_speed;
  } else if (Controls::down(Action::Sprint)) {
    _mode = Mode::Sprint;
    speed = param::sprint_speed;
  } else {
    _mode = Mode::Walk;
    speed = param::walk_speed;
  }

  // Heavy loot slows everything, but sneaking is slow already, so it only takes
  // part of the hit (half speed walking is about two thirds speed sneaking).
  float multiplier = _speed_multiplier;
  if (_mode == Mode::Sneak)
    multiplier = 1.f - (1.f - multiplier) * param::sneak_slowdown_share;
  body->set_velocity(dir * speed * _tile_size * multiplier);
  if (_mode != Mode::Idle)
    _parent->set_rotation(std::atan2(dir.y, dir.x));
}

const char *to_string(ThiefMovementComponent::Mode mode) {
  switch (mode) {
  case ThiefMovementComponent::Mode::Idle: return "IDLE";
  case ThiefMovementComponent::Mode::Sneak: return "SNEAK";
  case ThiefMovementComponent::Mode::Walk: return "WALK";
  case ThiefMovementComponent::Mode::Sprint: return "SPRINT";
  }
  return "";
}
