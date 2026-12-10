#pragma once
#include "game_system.hpp"
#include <SFML/System/Vector2.hpp>
#include <memory>
#include <string>

// The thing you're there to steal, and the catch that comes with carrying it.
// Each level's loot makes the getaway harder in a different way.
//
// It's set in the level file like this:
//   loot: Golden Idol speed=0.7 noise=1.5 size=1.2 two_handed
// Words without an '=' are the name, and all the settings are optional.
struct LootInfo {
  std::string name = "loot";
  float speed_multiplier = 1.f; // how fast the thief moves while carrying it (0.5 = half speed)
  float noise_multiplier = 1.f; // footstep volume and how far they're heard while carrying it
  bool two_handed = false;      // no throwing coins while carrying it
  float size = 1.f;             // how big it's drawn, times loot_size (just looks)
};

namespace Loot {
  // Reads the "loot:" line from the level file, or the defaults if there isn't
  // one. Throws a std::string on a bad value.
  LootInfo read_info();

  // Makes the loot object in the middle of `cell`, drawn on the Objects layer,
  // `size` times the usual size.
  std::shared_ptr<Entity> create(Scene &scene, const sf::Vector2i &cell, float size = 1.f);
}
