#pragma once
#include "ecm.hpp"
#include <memory>

// A guard's detection meter (0 to 1) for the thief. It goes up while the guard
// can see them, faster when they're close or moving quickly, and slowly drains
// when they're out of sight. The guard states read it (a full meter means
// chase), and it tints the guard and its cone from yellow to red.
class DetectionComponent : public Component {
public:
  // rate_multiplier scales how fast the meter fills (cameras are a bit quicker than guards).
  // feels_touch: bumping into the owner fills the meter almost at once (guards yes, cameras no).
  DetectionComponent(Entity *p, std::weak_ptr<Entity> target, float rate_multiplier = 1.f, bool feels_touch = true);
  DetectionComponent() = delete;

  void update(const float &dt) override;
  void render() override {}

  float get_level() const { return _level; }
  bool is_full() const { return _level >= 1.f; }
  bool sees_target() const { return _sees_target; }
  // True when the guard is already a bit alert (meter above 0) and the thief is
  // within guard_close_range with nothing in between. The guard then knows where
  // they are even outside its cone (it can hear them, basically). This keeps
  // get_last_seen() up to date but doesn't fill the meter.
  bool senses_target() const { return _senses_target; }
  // Either sees or senses them, so it knows exactly where the thief is.
  bool knows_position() const { return _sees_target || _senses_target; }
  // How much faster an alert guard should turn: 1 normally, going up to
  // guard_close_turn_boost the closer a sensed thief gets.
  float turn_boost() const { return _turn_boost; }
  // Where the thief was last seen (only means something once they have been).
  const sf::Vector2f &get_last_seen() const { return _last_seen; }
  // Which way the thief was moving when last seen, as a unit vector ({0,0} if they
  // never moved). Search uses it to guess where they went.
  const sf::Vector2f &get_last_heading() const { return _last_heading; }
  std::shared_ptr<Entity> get_target() const { return _target.lock(); }

private:
  std::weak_ptr<Entity> _target; // weak, the scene owns the thief
  float _rate_multiplier = 1.f;
  bool _feels_touch = true;
  float _level = 0.f;
  bool _sees_target = false;
  bool _senses_target = false;
  float _turn_boost = 1.f;
  sf::Vector2f _last_seen;
  sf::Vector2f _last_heading;
  sf::Vector2f _heading_anchor;
  bool _sees_target_before = false;
};
