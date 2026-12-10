#include "footstep_cmp.hpp"
#include "carry_cmp.hpp"
#include "game_parameters.hpp"
#include "level_system.hpp"
#include "noise.hpp"
#include "resources.hpp"
#include "thief_cmp.hpp"
#include <algorithm>
#include <cmath>
#include <random>

using param = Parameters;
using ls = LevelSystem;
using Mode = ThiefMovementComponent::Mode;

namespace {
std::default_random_engine &rng() {
  static std::default_random_engine e{std::random_device{}()};
  return e;
}

struct Gait {
  float stride; // tiles per step
  float volume; // 0..100
  float pitch;  // playback rate
  float noise;  // how far guards hear it, tiles (0 = they don't)
};

Gait gait_for(Mode mode) {
  switch (mode) {
  case Mode::Sneak: return {param::sneak_stride, param::sneak_step_volume, param::sneak_step_pitch, 0.f};
  case Mode::Sprint:
    return {param::sprint_stride, param::sprint_step_volume, param::sprint_step_pitch, param::sprint_step_noise};
  default: return {param::walk_stride, param::walk_step_volume, param::walk_step_pitch, param::walk_step_noise};
  }
}
}

FootstepComponent::FootstepComponent(Entity *p) : Component(p), _last_position(p->get_position()) {
  for (const char *path : param::step_sounds)
    _clips.push_back(Resources::get<sf::SoundBuffer>(path));
}

void FootstepComponent::update(const float &dt) {
  const sf::Vector2f pos = _parent->get_position();
  const sf::Vector2f moved = pos - _last_position;
  _last_position = pos;
  const float distance = std::sqrt(moved.x * moved.x + moved.y * moved.y) / ls::get_tile_size();

  auto move = _parent->get_component<ThiefMovementComponent>();
  if (!move)
    return;
  const Mode mode = move->get_mode();

  // Not moving (or pushing into a wall) means no progress. A quick stop, like the
  // frame between letting go of A and pressing D, keeps the rhythm going.
  if (mode == Mode::Idle || distance < 1e-4f) {
    _idle_time += dt;
    return;
  }
  if (_idle_time > param::step_rhythm_reset) // properly stopped, so start a fresh rhythm
    _phase = param::step_start_phase;        // and make the first step come quickly
  _idle_time = 0.f;

  const Gait gait = gait_for(mode);
  _phase += distance / gait.stride; // carries on through turns and speed changes
  if (_phase < 1.f)
    return;
  _phase -= std::floor(_phase);

  float volume = gait.volume;
  float noise = gait.noise;
  if (auto carry = _parent->get_component<CarryComponent>())
    if (carry->is_carrying()) {
      volume *= carry->get_info().noise_multiplier; // noisy loot makes louder steps...
      noise *= carry->get_info().noise_multiplier;  // ...that guards hear from further away
    }
  play_step(volume, gait.pitch);
  if (noise > 0.f)
    Noise::emit(_parent->get_position(), noise, NoiseKind::Footstep, param::step_wave_alpha); // sneaking doesn't get here, it's silent
}

void FootstepComponent::play_step(float volume, float pitch) {
  if (_clips.empty())
    return;

  // Pick a random clip, just never the same one twice in a row.
  size_t clip = 0;
  if (_clips.size() > 1) {
    std::uniform_int_distribution<size_t> pick(0, _clips.size() - 2);
    clip = pick(rng());
    if (clip >= _last_clip)
      ++clip;
  }
  _last_clip = clip;

  std::uniform_real_distribution<float> jitter(1.f - param::step_pitch_jitter,
                                               1.f + param::step_pitch_jitter);
  sf::Sound &voice = _voices[_next_voice];
  _next_voice = (_next_voice + 1) % _voices.size();
  voice.setBuffer(*_clips[clip]);
  voice.setPitch(pitch * jitter(rng()));
  voice.setVolume(std::min(100.f, volume * param::sfx_volume / 100.f));
  voice.play();
}
