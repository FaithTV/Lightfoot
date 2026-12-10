#pragma once

// Builds the physics for the loaded level.
namespace LevelBuilder {
  // Makes static Box2D boxes for all the wall tiles. Walls in a row get merged
  // into one long box, so there are far fewer bodies and no seams for the thief
  // to catch on. They belong to the physics world and go away when GameSystem
  // makes a new one on the next scene change.
  void create_wall_colliders();
}
