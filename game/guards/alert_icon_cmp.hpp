#pragma once
#include "ecm.hpp"
#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <string>

// Shows what a guard is up to: "?" when it's suspicious, "!" when it's chasing,
// and a grey "..." when it ignores a noise it's fed up with. The icon pops
// (grows, then settles) whenever it changes and bobs a little while it's up.
// The "?" and "!" also play a sound, quieter the further the guard is from the
// thief. Drawn on the Overhead layer.
namespace AlertIcons {
  // Plays the suspicious sound (nothing -> "?") or the alert sound (-> "!") when
  // the icon on `source` (a guard or camera) changes. Anything else is silent.
  void play_pop(sf::Sound &sound, Entity *source, const std::string &from, const std::string &to);
}

class AlertIconComponent : public Component {
public:
  explicit AlertIconComponent(Entity *p);
  AlertIconComponent() = delete;

  void update(const float &dt) override;
  void render() override;
  const std::string &shown() const { return _shown; } // "", "?", "!" or "..."

private:
  sf::Text _text;
  sf::Sound _sound;
  std::string _shown;   // "", "?", "!" or "..."
  float _pop_timer = 0.f;
  float _time = 0.f;
};
