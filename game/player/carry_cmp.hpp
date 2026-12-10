#pragma once
#include "ecm.hpp"
#include "loot.hpp"
#include <SFML/Audio.hpp>
#include <memory>

// The thief's hands. E picks the loot up when you're close enough, Q drops it
// where you're standing. While you're carrying it the loot's drawback kicks in
// (slower, noisier, or no throwing) and it's drawn on top of the thief.
class CarryComponent : public Component {
public:
  CarryComponent(Entity *p, std::weak_ptr<Entity> loot, const LootInfo &info);
  CarryComponent() = delete;

  void update(const float &dt) override;
  void render() override {}

  bool is_carrying() const { return _carrying; }
  // Close enough to pick the loot up (and not already holding it).
  bool can_pick_up() const;
  const LootInfo &get_info() const { return _info; }

private:
  std::weak_ptr<Entity> _loot; // weak, the scene owns the loot
  LootInfo _info;
  bool _carrying = false;
  sf::Sound _pickup_sound;

  void pick_up();
  void drop();
};
