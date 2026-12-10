#pragma once
#include <SFML/Graphics/Color.hpp>

// All the tuning numbers live here, so balancing the game doesn't mean digging
// through the code. Speeds and distances are in tiles wherever possible, because
// the tile size changes from level to level to fit each map on screen.
struct Parameters {
  // --- Window / timing ---
  static constexpr unsigned game_width = 1280; // logical resolution, everything is drawn at 1280x720 and scaled
  static constexpr unsigned game_height = 720;
  static constexpr float time_step = 1.f / 60.f;
  static constexpr float hud_height = 40.f; // top band reserved for the HUD
  // Score (see scenes/score.hpp).
  static constexpr float score_base = 1000.f;
  static constexpr float score_suspicion_cost = 75.f; // each time a guard or camera goes "?"
  static constexpr float score_alarm_cost = 300.f;    // each "!" (a chase or a camera alarm)
  static constexpr float score_time_bonus = 5.f;      // per second under par (or lost per second over)
  static constexpr float score_time_cap = 300.f;      // most the clock can add or take away
  static constexpr float default_par_time = 120.f;    // seconds, for a level without a "par:" line
  static constexpr int score_rating_s = 1100;         // S also needs no alarms
  static constexpr int score_rating_a = 950;
  static constexpr int score_rating_b = 750;
  static constexpr int score_rating_c = 500;
  static constexpr float hint_height = 44.f; // strip at the bottom for tutorial hints (only reserved if the level has some)

  // --- Thief movement (tiles per second) ---
  static constexpr float sneak_speed = 2.0f;
  static constexpr float walk_speed = 4.0f;
  static constexpr float sprint_speed = 7.0f;
  static constexpr float thief_radius = 0.3f; // in tiles
  static constexpr float pickup_reach = 0.9f; // tiles from thief centre to loot centre
  static constexpr float loot_size = 0.45f;   // loot square side, in tiles
  static constexpr float heavy_loot_speed = 0.5f;     // "heavy" loot: half speed walking and sprinting
  static constexpr float sneak_slowdown_share = 0.66f; // sneaking feels this share of a loot's slowdown (half -> a third slower)

  // --- Guards ---
  static constexpr float guard_patrol_speed = 2.5f;  // tiles per second
  static constexpr float guard_waypoint_wait = 1.0f; // seconds paused at each waypoint
  static constexpr float guard_size = 0.35f;         // triangle radius, in tiles
  static constexpr float guard_body_radius = 0.3f;   // how far guards keep from walls when they cut corners, in tiles
  static constexpr float guard_chase_speed = 7.2f;   // tiles per second. A hair faster than the thief's sprint (7): it runs straight at you, so it doesn't need much more
  static constexpr float guard_repath_interval = 0.2f; // seconds between re-planning the path during a chase
  static constexpr float guard_lose_sight_time = 1.5f;  // chase -> search if the thief stays hidden this long once the guard reaches the last spot
  static constexpr float guard_chase_predict = 3.f;     // tiles: a chasing guard that loses sight runs this far past the last spot, the way you were going
  static constexpr float guard_chase_give_up = 4.0f;    // chase -> search after this long out of sight, wherever the guard is
  static constexpr float guard_search_turns = 1.25f;   // how many full turns a searching guard spins before giving up
  static constexpr float guard_search_spin_speed = 3.5f; // radians per second while spinning
  // Close range: once a guard is a bit alert (meter above 0) it can sense a thief
  // this close even outside its cone, as long as there's no wall in between. It also
  // turns faster the closer you are, so you can't just run circles around it.
  static constexpr float guard_close_range = 2.5f;      // tiles
  static constexpr float guard_close_turn_boost = 5.f;  // turn speed multiplier when touching (1 at the edge of the range)
  static constexpr float heading_sample = 0.3f;         // how far the thief has to move before we measure its heading again
  static constexpr float guard_turn_speed = 3.0f;      // max radians per second when turning to look
  static constexpr float guard_turn_lerp = 8.0f;       // how quickly a guard eases round to look at something (higher = snappier)
  static constexpr float guard_walk_turn_lerp = 12.0f; // ease rate for turning to face the walking direction
  static constexpr float guard_walk_turn_speed = 8.0f; // max radians per second while walking
  static constexpr float guard_sentry_turn_interval = 3.0f; // seconds a sentry with several facings looks each way
  static constexpr float guard_suspicious_linger = 2.0f; // seconds a suspicious guard keeps looking after it loses sight of you
  static constexpr float guard_spotted_turn_boost = 2.2f; // a suspicious guard turns this much faster while you're actually in its cone
  static constexpr float guard_peek_distance = 1.5f;      // tiles a suspicious guard steps towards where you vanished, to check
  static constexpr float guard_peek_speed = 1.6f;         // tiles per second, a careful step

  // --- Alert icons ("?" suspicious, "!" chasing) ---
  static constexpr float alert_icon_size = 0.8f;  // character size, in tiles
  static constexpr float alert_pop_time = 0.25f;  // seconds for the pop animation to settle
  static constexpr float alert_pop_scale = 0.8f;  // how much bigger the icon starts when it pops

  // --- Vision ---
  static constexpr float vision_range = 6.f;          // tiles
  static constexpr float vision_fov_degrees = 70.f;   // full cone angle
  static constexpr int vision_rays = 48;              // cone smoothness

  // --- Detection meter (0..1) ---
  static constexpr float detect_rate = 1.1f;          // per second, right up close while walking
  static constexpr float guard_touch_range = 0.85f;   // tiles between centres that count as bumping into a guard
  static constexpr float guard_touch_detect_rate = 5.f; // per second while touching: a full meter in about a fifth of a second
  static constexpr float detect_far_factor = 0.25f;   // rate multiplier at the far edge of the cone
  static constexpr float detect_decay = 0.25f;        // per second while you're out of sight
  static constexpr float detect_idle_factor = 0.6f;   // movement multipliers
  static constexpr float detect_sneak_factor = 0.75f;
  static constexpr float detect_walk_factor = 1.0f;
  static constexpr float detect_sprint_factor = 4.0f; // sprinting through a cone gets you noticed very quickly
  static constexpr float catch_distance = 0.6f;       // tiles between centres that count as caught

  // --- Colours (grey walls, navy floor, cyan thief) ---
  static inline const sf::Color floor_colour{20, 28, 58};
  static inline const sf::Color wall_colour{120, 124, 134};
  static inline const sf::Color exit_colour{40, 170, 90};
  static inline const sf::Color loot_colour{235, 190, 50};
  static inline const sf::Color door_colour{130, 90, 50};
  static inline const sf::Color fusebox_colour{230, 120, 40};
  static inline const sf::Color camera_colour{60, 110, 230};
  static inline const sf::Color cover_colour{55, 60, 75};
  static inline const sf::Color thief_colour{0, 230, 230};
  static inline const sf::Color guard_patrol_colour{240, 210, 60};
  static inline const sf::Color guard_alert_colour{230, 40, 40};
  static inline const sf::Color cone_calm_colour{255, 240, 150, 55};
  static inline const sf::Color cone_alert_colour{255, 60, 60, 80};
  static inline const sf::Color meter_low_colour{240, 150, 40};  // the meter goes orange -> red
  static inline const sf::Color meter_high_colour{230, 30, 30};

  // --- Audio ---
  // Every sound file has been loudness-matched (tools/loudness.py, -28), so these
  // volumes are the actual mix: how loud each sound should be next to the others,
  // not fixes for files that happen to be loud or quiet.
  static constexpr float sfx_volume = 100.f;        // master volume for sound effects, 0..100

  // Footsteps use the same sound at every speed, just at a different pace.
  // Time between steps is stride / speed: about 0.55 s sneaking, 0.4 s walking, 0.3 s sprinting.
  static constexpr float sneak_stride = 1.1f;       // tiles per step
  static constexpr float walk_stride = 1.6f;
  static constexpr float sprint_stride = 2.1f;
  static constexpr float sneak_step_volume = 35.f;  // 0..100
  static constexpr float walk_step_volume = 65.f;
  static constexpr float sprint_step_volume = 90.f;
  static constexpr float sneak_step_pitch = 0.92f;  // a bit softer and heavier
  static constexpr float walk_step_pitch = 1.0f;
  static constexpr float sprint_step_pitch = 1.08f; // a bit quicker and sharper
  static constexpr float step_pitch_jitter = 0.05f; // +/- random pitch per step
  static constexpr float step_rhythm_reset = 0.35f; // seconds standing still before the step rhythm starts over
  static constexpr float step_start_phase = 0.7f;   // after a restart the first step comes quickly (30% of a stride in)
  static constexpr const char *step_sounds[] = {
      "resources/sounds/footsteps/wood_step_01.wav", "resources/sounds/footsteps/wood_step_02.wav",
      "resources/sounds/footsteps/wood_step_03.wav", "resources/sounds/footsteps/wood_step_04.wav",
      "resources/sounds/footsteps/wood_step_05.wav", "resources/sounds/footsteps/wood_step_06.wav"};

  // --- Music (see resources/music/CREDITS.md) ---
  // The music files are about 12 dB louder than the sound effects, so this is
  // kept low to leave room for footsteps and coins.
  static constexpr float music_volume = 14.f;       // 0..100
  static constexpr float music_duck = 0.45f;         // music gets quieter by this much when paused, caught or escaped
  static constexpr const char *default_music = "resources/music/sneaky_quirky_a.ogg"; // for the menu, and any level without a music: line

  // --- Event sounds (loudness-matched like the rest, these just set the mix) ---
  static constexpr float loot_pickup_volume = 75.f;
  static constexpr float guard_alert_volume = 85.f;      // a guard's or camera's "!" (a chase or alarm starts)
  static constexpr float guard_suspicious_volume = 55.f; // a guard's or camera's "?" appears
  static constexpr float guard_sound_hear_range = 16.f;  // tiles from the thief before "?" and "!" fade down to the minimum
  static constexpr float guard_sound_min_volume = 0.35f; // never quieter than this, so a far-off alert still gets noticed
  static constexpr float caught_volume = 90.f;
  static constexpr float escaped_volume = 80.f;
  static constexpr const char *loot_pickup_sound = "resources/sounds/loot/pickup_treasure.wav";
  static constexpr const char *guard_alert_sound = "resources/sounds/guards/guard_alert.wav";
  static constexpr const char *guard_suspicious_sound = "resources/sounds/guards/guard_suspicious.wav";
  static constexpr const char *caught_sound = "resources/sounds/player/player_caught.wav";
  static constexpr const char *escaped_sound = "resources/sounds/player/player_escaped.wav";

  // --- Doors ---
  static constexpr float door_thickness = 0.18f;   // panel thickness, in tiles
  static constexpr float door_reach = 1.3f;        // how close the thief has to be to use a door, in tiles from its centre
  static constexpr float guard_door_reach = 0.9f;  // guards open a closed door when they get this close on their way through
  static constexpr float door_swing_rate = 12.f;   // how fast the panel swings
  static constexpr float door_volume = 80.f;       // 0..100, right next to the door
  static constexpr float door_hear_range = 14.f;   // tiles until the door sound fades down to door_min_volume
  static constexpr float door_min_volume = 0.15f;  // fraction of the volume left for doors far away
  static constexpr const char *door_sound = "resources/sounds/doors/door_wood_latch.wav";

  // --- Coins (thrown to distract guards) ---
  static constexpr int start_coins = 3;              // per level, unless the level file has a coins: N line
  static constexpr float coin_radius = 0.1f;         // tiles
  static constexpr float coin_throw_range = 7.f;     // max throw distance, tiles
  static constexpr float coin_min_throw = 1.f;       // the closest a coin can land, tiles
  static constexpr float coin_damping = 3.f;         // linear damping in the air: it travels roughly speed / damping
  static constexpr float coin_slide_damping = 9.f;   // once it lands it slides a little and stops
  static constexpr float coin_restitution = 0.45f;   // how bouncy walls are
  static constexpr float coin_land_speed = 1.5f;     // tiles/s, below this the coin counts as landed
  static constexpr float coin_bounce_angle = 35.f;   // a sudden change of direction this big (degrees) counts as a bounce
  static constexpr float coin_land_noise = 3.f;      // how far the landing is heard, in tiles through the walkable grid
  static constexpr float coin_bounce_noise = 2.f;
  static constexpr float coin_pickup_reach = 0.6f;   // tiles, walk over a coin that's landed to pick it back up
  static constexpr float coin_toss_volume = 35.f;    // 0..100, the flick as it leaves your hand
  static constexpr float coin_clink_volume = 90.f;   // landing, right next to you
  static constexpr float coin_pickup_volume = 40.f;
  static constexpr float coin_hear_range = 16.f;     // tiles until a clink fades down to coin_min_volume (what the player hears)
  static constexpr float coin_min_volume = 0.2f;
  static constexpr float aim_dot_spacing = 0.45f;    // tiles between the dots of the aim preview
  static constexpr float aim_arc_height = 0.12f;     // how much the arc bulges, as a fraction of the throw length
  static constexpr const char *coin_toss_sound = "resources/sounds/coins/coin_toss.wav";
  static constexpr const char *coin_clink_sound = "resources/sounds/coins/coin_clink.wav";
  static inline const sf::Color coin_colour{250, 205, 60};
  static inline const sf::Color aim_colour{255, 255, 255, 170};
  static inline const sf::Color aim_blocked_colour{255, 120, 90, 170};

  // --- Noise and hearing ---
  // All in tiles, measured through the walkable grid. Sneaking makes no noise.
  static constexpr float walk_step_noise = 2.5f;     // a walking step
  static constexpr float sprint_step_noise = 5.5f;   // a sprinting step (the thief sprints at 7 tiles/s)
  static constexpr float step_wave_alpha = 0.45f;    // footstep waves are drawn fainter than coin waves
  static constexpr float door_noise = 4.f;           // the thief opening or closing a door
  // How sound waves are drawn: a bright front moves out over the tiles the sound
  // actually reaches (the same flood the guards hear with) and fades behind it.
  static constexpr float noise_wave_speed = 10.f;    // tiles per second. Guards hear the noise when the front gets to them
  static constexpr float noise_wave_trail = 3.5f;    // tiles of glow trailing behind the front
  static constexpr float noise_wave_inset = 0.08f;   // gap around each lit tile, as a fraction of a tile
  static inline const sf::Color noise_wave_colour{200, 225, 255, 210};
  static constexpr float guard_investigate_look = 2.5f;  // seconds spent looking around where the noise came from
  static constexpr float guard_look_sweep = 1.0f;        // radians to each side when looking around
  static constexpr float guard_look_period = 1.25f;      // seconds per look to one side

  // --- Alert sharing (a chasing guard calls for help) ---
  // The shout is a noise like any other (goes round corners, not through walls),
  // but guards who hear it run to where the thief was last seen.
  static constexpr float guard_alert_noise = 9.f;        // how far the shout carries, tiles through the walkable grid
  static constexpr float guard_alert_interval = 2.5f;    // seconds between shouts while the guard can still see the thief
  static inline const sf::Color alert_wave_colour{255, 110, 90, 210}; // shouts are drawn red instead of blue-white

  // --- Security cameras (c tiles) ---
  static constexpr float camera_vision_range = 7.f;      // tiles
  static constexpr float camera_fov_degrees = 50.f;      // full cone angle, a bit narrower than a guard's
  static constexpr float camera_sweep_degrees = 90.f;    // total sweep, centred on the direction facing away from its wall
  static constexpr float camera_sweep_period = 7.f;      // seconds for one full sweep there and back
  static constexpr float camera_track_margin_degrees = 20.f; // how far past the ends of its sweep it can turn to follow you
  static constexpr float camera_turn_speed = 1.6f;       // max radians per second, sweeping or following
  static constexpr float camera_alert_noise = 24.f;      // alarm range, tiles through the walkable grid (a guard's shout is 9)
  static constexpr float camera_detect_multiplier = 1.3f; // cameras fill their meter this much faster than a guard

  // --- Distraction fatigue ---
  // After this many coins that turned out to be nothing, a guard ignores coins...
  static constexpr int guard_coin_fatigue_limit = 2;
  // ...until this long goes by without another wasted trip. It forgets one
  // each time.
  static constexpr float guard_fatigue_recover = 25.f;
  static constexpr float guard_shrug_time = 1.5f;        // how long the "..." shows after a guard ignores a noise
  static inline const sf::Color shrug_colour{190, 190, 200};

  // --- Debug overlay (F1, and F2 for fast detection while it's open) ---
  static constexpr float debug_detect_boost = 6.f;       // speeds detection up for testing chases
  static constexpr unsigned debug_text_size = 13;

  // --- Assets ---
  static constexpr float hud_gap = 32.f;         // pixels between the HUD's objective, coins and prompts
  static constexpr float hud_coin_radius = 7.f;  // pixels, the coins-in-hand icons
  static constexpr float hud_coin_spacing = 5.f; // pixels between them
  static constexpr const char *font_path = "resources/fonts/RobotoMono-Regular.ttf";
  struct LevelEntry {
    const char *name;
    const char *path;
    const char *group; // menu button the level sits under ("Tutorials", "Museum"), or nullptr for its own button
  };
  // Play order (Enter - Next after escaping follows this) and menu order.
  static constexpr LevelEntry levels[] = {
      {"Tutorial 1: Coins", "resources/levels/tutorial_1.txt", "Tutorials"},
      {"Tutorial 2: Patrols", "resources/levels/tutorial_2.txt", "Tutorials"},
      {"Tutorial 3: Sound", "resources/levels/tutorial_3.txt", "Tutorials"},
      {"Museum 1: Main Hall", "resources/levels/museum.txt", "Museum"},
      {"Museum 2: Sculpture Court", "resources/levels/museum_sculpture_court.txt", "Museum"},
      {"Museum 3: Night Vault", "resources/levels/museum_night_vault.txt", "Museum"},
      {"Bank 1: Teller Hall", "resources/levels/bank_1.txt", "Bank"},
      {"Bank 2: Deposit Boxes", "resources/levels/bank_2.txt", "Bank"},
      {"Bank 3: Main Vault", "resources/levels/bank_3.txt", "Bank"},
  };
};
