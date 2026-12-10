#pragma once
#include <string>

// Scoring a run, and the best score for each level (saved to scores.cfg in
// %APPDATA%/Lightfoot, one "level path=points time rating" line per level).
//
// A run starts at score_base points. Every guard or camera that goes "?" costs
// score_suspicion_cost, every "!" (a chase or a camera alarm) costs
// score_alarm_cost, and each second under the level's par time ("par: 90" in
// the level file) earns score_time_bonus (each second over loses it), capped at
// score_time_cap either way. The rating is a letter from the total; S also needs
// no alarms at all.
namespace Score {
  struct Run {
    float time = 0.f;    // seconds of play (pauses don't count)
    int suspicions = 0;  // times a guard or camera went "?"
    int alarms = 0;      // times one went "!"
  };

  struct Result {
    int points = 0;
    std::string rating; // "S", "A", "B", "C" or "D"
  };

  Result rate(const Run &run, float par);

  struct Best {
    int points = -1; // -1: never escaped
    float time = 0.f;
    std::string rating;
  };
  Best best(const std::string &level_path);
  // Saves this result if it beats the best for the level. True if it did.
  bool record(const std::string &level_path, const Run &run, const Result &result);

  std::string time_text(float seconds); // "1:05"
}
