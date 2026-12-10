#include "hearing_cmp.hpp"
#include "game_parameters.hpp"
#include <algorithm>

using param = Parameters;

int HearingComponent::fatigue_limit(NoiseKind kind) {
  switch (kind) {
  case NoiseKind::Coin: return param::guard_coin_fatigue_limit;
  default: return 0; // footsteps, doors and shouts never get old
  }
}

void HearingComponent::update(const float &dt) {
  _shrug_timer = std::max(0.f, _shrug_timer - dt);
  for (size_t i = 0; i < kinds; ++i) {
    if (_fatigue[i] == 0)
      continue;
    _recover_timer[i] -= dt;
    if (_recover_timer[i] <= 0.f) {
      --_fatigue[i];
      _recover_timer[i] = param::guard_fatigue_recover;
    }
  }
}

void HearingComponent::hear(const sf::Vector2f &where, float strength, NoiseKind kind) {
  if (is_fatigued(kind)) {
    _shrug_timer = param::guard_shrug_time; // "not falling for that again"
    return;
  }
  const bool alert = kind == NoiseKind::Alert;
  const bool holding_alert = _heard && _noise.kind == NoiseKind::Alert;
  if (!_heard || (alert && !holding_alert) || (alert == holding_alert && strength > _noise.strength)) {
    _heard = true;
    _noise = {where, strength, kind};
  }
}

void HearingComponent::tire(NoiseKind kind) {
  if (fatigue_limit(kind) <= 0)
    return;
  int &count = _fatigue[index(kind)];
  count = std::min(count + 1, fatigue_limit(kind));
  _recover_timer[index(kind)] = param::guard_fatigue_recover; // the clock starts again after every wasted trip
}

bool HearingComponent::is_fatigued(NoiseKind kind) const {
  const int limit = fatigue_limit(kind);
  return limit > 0 && _fatigue[index(kind)] >= limit;
}
