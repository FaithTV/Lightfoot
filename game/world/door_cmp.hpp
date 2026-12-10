#pragma once
#include "ecm.hpp"
#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <memory>
#include <vector>

// A door on a 'd' tile. Doors start closed.
//  - Closed, it blocks movement (a static Box2D body), sight and sound.
//  - The thief opens and closes it with E from within door_reach tiles. It won't
//    close on anyone standing in the doorway.
//  - Guards plan paths straight through doors and open them when they get within
//    guard_door_reach, so a shut door slows them down but doesn't stop them.
//  - The panel swings 90 degrees on its hinge, away from whoever opens it, and
//    closes back the same way.
//  - It plays the door sound, quieter the further away the thief is.
//
// The thief opening or closing a door is a noise guards can hear (door_noise
// tiles). Guards opening doors don't make noise for other guards.
class DoorComponent : public Component {
public:
  DoorComponent(Entity *p, const sf::Vector2i &cell, std::weak_ptr<Entity> thief,
                std::vector<std::weak_ptr<Entity>> guards);
  DoorComponent() = delete;

  void update(const float &dt) override;
  void render() override;

  bool is_open() const { return _open; }
  // Is the thief close enough to use this door?
  bool thief_in_reach() const;

private:
  sf::Vector2i _cell;
  std::weak_ptr<Entity> _thief;
  std::vector<std::weak_ptr<Entity>> _guards;
  bool _open = false;
  bool _horizontal;        // the panel runs along x (walls to its left and right)
  float _swing = 0.f;      // how far it's swung, 0 = closed, 1 = fully open
  float _swing_side = 1.f; // +1 or -1, which way it swung (away from whoever opened it)
  sf::RectangleShape _panel;
  sf::Sound _sound;

  // opener is whoever's opening or closing it (the thief or a guard). Doors swing
  // away from them.
  void set_open(bool open, bool by_thief, const Entity &opener);
  bool doorway_occupied() const;
  float distance_to(const Entity &e) const; // in tiles
};
