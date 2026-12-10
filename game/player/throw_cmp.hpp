#pragma once
#include "ecm.hpp"
#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <vector>

class Scene;

// The thief's coin throwing. Hold left mouse to aim: a dotted arc shows where
// the coin will land (red at the end if it'll hit a wall and bounce). Let go
// to throw. The throw is as long as the distance to the mouse, kept between
// coin_min_throw and coin_throw_range tiles. Two-handed loot stops you throwing.
class ThrowComponent : public Component {
public:
  ThrowComponent(Entity *p, Scene *scene, int coins); // pointer, because add_component copies its arguments
  ThrowComponent() = delete;

  void update(const float &dt) override;
  void render() override;

  int get_coins() const { return _coins; }
  // False if you're out of coins or carrying two-handed loot.
  bool can_throw() const;
  bool hands_full() const; // carrying two-handed loot
  void add_coin();         // picked a coin back up

private:
  Scene *_scene;
  int _coins;
  bool _aiming = false;
  sf::Vector2f _target; // where the coin will land (or hit a wall)
  std::vector<sf::CircleShape> _dots;
  sf::CircleShape _marker;
  sf::Sound _toss;
  sf::Sound _pickup;

  void update_preview();
  void throw_coin();
};
