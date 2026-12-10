#pragma once
#include "ecm.hpp"
#include "noise.hpp"
#include <array>

// A guard's ears. Noise::process calls hear() when a noise reaches the guard's
// tile. The guard states check has_heard() and take() the noise so it only gets
// reacted to once. If a few noises arrive before the guard deals with them, a
// shout from another guard wins, otherwise the loudest one is kept.
//
// Distraction fatigue: whenever a guard checks out a noise and finds nothing,
// its state calls tire(kind). Once that kind has fooled it fatigue_limit(kind)
// times, the guard ignores it (and shrugs, the "..." icon) until
// guard_fatigue_recover seconds pass without another wasted trip, which takes
// one off the count. Only coins wear guards out. Footsteps, doors and shouts
// are always worth a look.
class HearingComponent : public Component {
public:
  struct Heard {
    sf::Vector2f where; // for a shout, this is where the thief was seen
    float strength = 0.f;
    NoiseKind kind = NoiseKind::Footstep;
  };

  explicit HearingComponent(Entity *p) : Component(p) {}
  HearingComponent() = delete;

  void update(const float &dt) override;
  void render() override {}

  // strength is 1 at the source and 0 at the edge of the noise's radius.
  void hear(const sf::Vector2f &where, float strength, NoiseKind kind);
  bool has_heard() const { return _heard; }
  // Gives you the noise and forgets about it.
  Heard take() {
    _heard = false;
    return _noise;
  }
  void forget() { _heard = false; }

  // Checked out a noise of this kind and it was nothing.
  void tire(NoiseKind kind);
  bool is_fatigued(NoiseKind kind) const;
  int get_fatigue(NoiseKind kind) const { return _fatigue[index(kind)]; }
  // True for a moment after ignoring a noise (that's what shows the "...").
  bool is_shrugging() const { return _shrug_timer > 0.f; }

  // How many wasted trips of this kind until the guard ignores it (0 = never).
  static int fatigue_limit(NoiseKind kind);

private:
  static constexpr size_t kinds = static_cast<size_t>(NoiseKind::Count);
  static size_t index(NoiseKind kind) { return static_cast<size_t>(kind); }

  bool _heard = false;
  Heard _noise;
  std::array<int, kinds> _fatigue{};
  std::array<float, kinds> _recover_timer{};
  float _shrug_timer = 0.f;
};
