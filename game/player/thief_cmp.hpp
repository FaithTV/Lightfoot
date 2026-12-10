#pragma once
#include "ecm.hpp"

class PhysicsComponent;

// The player's movement, at three speeds: sneak (slow and silent), walk (a bit
// of noise) and sprint (fast and loud). It drives the physics body, so Box2D
// deals with walls. There's no acceleration or sliding, so the controls feel tight.
class ThiefMovementComponent : public Component {
public:
  enum class Mode { Idle, Sneak, Walk, Sprint };

  // tile_size turns the tiles-per-second speeds in Parameters into pixels.
  ThiefMovementComponent(Entity *p, float tile_size);
  ThiefMovementComponent() = delete;

  void update(const float &dt) override;
  void render() override {}

  Mode get_mode() const { return _mode; }
  // For loot that slows you down, 0.5 = half speed.
  void set_speed_multiplier(float m) { _speed_multiplier = m; }
  float get_speed_multiplier() const { return _speed_multiplier; }

private:
  float _tile_size;
  float _speed_multiplier = 1.f;
  Mode _mode = Mode::Idle;
};

const char *to_string(ThiefMovementComponent::Mode mode);
