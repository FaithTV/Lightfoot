#pragma once
#include "ecm.hpp"
#include <memory>
#include <vector>

// Sounds that guards can hear. Sound travels through the walkable grid, so it
// goes round corners but not through walls.
//
// emit() queues a noise somewhere with a radius in tiles. process() then spreads
// each one out over the grid (Dijkstra, 8 directions, no cutting corners, walls
// and closed doors block it). Each guard in range is told about it when the wave
// front actually reaches its tile, and the same tiles get drawn as a sound wave,
// so the player can see the sound pour round corners and stop at walls. That way
// you can always tell why a guard reacted.
//
// NoiseKind is what made the noise. Guards investigate all of them, but they get
// bored of distractions (see HearingComponent) and a shout from another guard
// beats everything else.
enum class NoiseKind { Footstep, Door, Coin, Alert, Count };

namespace Noise {
  // visibility is how bright the wave is drawn (1 = full, footsteps use less).
  void emit(const sf::Vector2f &position, float radius_tiles, NoiseKind kind, float visibility = 1.f);
  // A chasing guard shouting for help. It spreads out from the guard like any
  // other noise, but whoever hears it is told where the thief was seen, and the
  // guard doing the shouting doesn't hear itself.
  void emit_alert(const Entity *guard, const sf::Vector2f &thief_seen_at, float radius_tiles);

  // Called once a frame by the level scene, after the entities have updated.
  void process(const std::vector<std::shared_ptr<Entity>> &listeners, float dt);
  // Draws the waves on the Floor layer, under the characters.
  void render();
  // Throw away queued noises and waves (when a scene loads or unloads).
  void clear();
}
