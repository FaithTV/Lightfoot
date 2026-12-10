#pragma once
#include <string>

// Background music. One looping track at a time, streamed from disk. Asking
// for the track that's already playing does nothing, so the menu and levels
// that use the same track just carry on without restarting it.
namespace Music {
  // Start looping `path` (like "resources/music/sneaky_quirky_a.ogg").
  void play(const std::string &path);
  void stop();
  // Turns it down while paused or on the caught/escaped screens.
  void set_ducked(bool ducked);
  // Let go of the stream before the program exits (call it after GameSystem::start returns).
  void shutdown();
  // Which track a level wants: its "music: name" line (a file in resources/music,
  // without the .ogg), or default_music if it doesn't say.
  std::string for_current_level();
}
