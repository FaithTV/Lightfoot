#pragma once
#include "ecm.hpp"
#include <SFML/Audio.hpp>
#include <array>
#include <memory>
#include <vector>

// The thief's footsteps (only the thief, guard footsteps would just be clutter).
// Every speed uses the same clips, what changes is the pace:
//   sneak   slow, quiet, slightly lower
//   walk    in between
//   sprint  fast, loud, slightly higher
//
// The steps follow a phase (0 to 1) that moves on by distance travelled /
// stride. It carries on through changes of direction and speed so the steps stay
// in time, and only resets after you've stood still for a moment (the first step
// then comes quickly). Walking into a wall doesn't move it on, so that's silent,
// and the loot's slowdown slows the rhythm down too. Noisy loot makes steps louder.
//
// Walking and sprinting steps are also noises guards can hear (walk_step_noise /
// sprint_step_noise tiles, times the loot's noise multiplier). Sneaking steps
// are just for the player.
class FootstepComponent : public Component {
public:
  explicit FootstepComponent(Entity *p);
  FootstepComponent() = delete;

  void update(const float &dt) override;
  void render() override {}

private:
  std::vector<std::shared_ptr<sf::SoundBuffer>> _clips;
  std::array<sf::Sound, 4> _voices; // so steps can overlap without cutting each other off
  size_t _next_voice = 0;
  size_t _last_clip = 0;
  sf::Vector2f _last_position;
  float _phase = 0.f;      // how close we are to the next step, 0..1
  float _idle_time = 1e9f; // how long the thief has been standing still

  void play_step(float volume, float pitch);
};
