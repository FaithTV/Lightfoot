#pragma once
#include "debug_overlay.hpp"
#include "score.hpp"
#include <map>
#include "game_system.hpp"
#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <memory>
#include <string>
#include <vector>

class MenuScene : public Scene {
public:
  void load() override;
  void update(const float &dt) override;
  void render() override;
private:
  sf::Text _title;
  sf::Text _prompt;
  // The main page has a button per level group ("Tutorials", "Museum"), any
  // ungrouped levels, and "Options". A group's page lists its levels plus "Back".
  // Each item is a level index, open_group - n for group n, or one of these.
  static constexpr int back = -1, open_options = -2, open_group = -10;
  std::vector<int> _entries;
  std::vector<sf::Text> _items;
  std::vector<std::string> _groups; // in the order they first appear in the level list
  int _group = -1; // the page being shown: a group index, or -1 for the main page.
                   // Remembered, so finishing a level brings you back to its page.
  size_t _selected = 0;
  float _items_top = 0.f;

  void build_page();
  void refresh_items();
};

// Plays any level file. The same scene gets reused for every level.
class LevelScene : public Scene {
public:
  void set_level(const std::string &path) { _level_path = path; }
  void load() override;
  void unload() override;
  void update(const float &dt) override;
  void render() override;
private:
  enum class Status { Playing, Paused, Won, Caught };

  std::string _level_path;
  Status _status = Status::Playing;
  std::shared_ptr<Entity> _thief;
  std::shared_ptr<Entity> _loot;
  std::vector<std::shared_ptr<Entity>> _guards;
  std::vector<std::shared_ptr<Entity>> _doors;
  std::vector<std::shared_ptr<Entity>> _cameras;
  sf::Text _hud;             // the objective, top left, in bold
  std::vector<sf::CircleShape> _coin_icons; // one little coin per coin in hand
  sf::Text _hud_extra;       // after the coins: "hands full", the door prompt
  sf::Text _overlay_text;
  sf::Sound _end_sound;      // caught / escaped
  sf::Text _hint;            // the level's hint lines, along the bottom
  std::string _hint_raw;     // the hint before {action} names are filled in
  bool _texts_for_pad = false; // which device the prompts were last written for
  int _next_level = -1;      // index into Parameters::levels, or -1 if this is the last one
  sf::RectangleShape _overlay;
  sf::Text _meter_label;
  sf::Text _timer;           // run time, left of the detection meter
  Score::Run _run;           // this attempt's time and how often guards noticed you
  float _par = 0.f;          // the level's par time, seconds
  std::map<const Entity *, std::string> _icons_seen; // each guard/camera's icon last frame
  Score::Result _result;     // set when you escape
  Score::Best _old_best;     // the best before this run
  bool _new_best = false;
  sf::RectangleShape _meter_back;
  sf::RectangleShape _meter_fill;
  DebugOverlay _debug;

  void set_status(Status s);
  void refresh_texts(); // overlay and hint text, with the current controls filled in
  float max_detection() const;   // the most alarmed guard or camera, 0..1
  bool thief_caught() const;     // a chasing guard is touching the thief
  bool carrying_loot() const;
  void count_alerts(); // adds new "?" and "!" icons to the run's tally
};

// Options: graphics (resolution, window mode) and control remapping. Saves to
// settings.cfg whenever something changes.
class OptionsScene : public Scene {
public:
  void load() override;
  void update(const float &dt) override;
  void render() override;
private:
  enum class Page { Root, Graphics, Controls };
  Page _page = Page::Root;
  size_t _row = 0;
  int _column = 0;          // on the Controls page: 0 = keyboard/mouse, 1 = controller
  bool _waiting = false;    // waiting for the new key/button to bind
  float _wait_time = 0.f;
  std::string _message;     // a line of feedback under the list
  std::vector<sf::Vector2u> _resolutions;
  size_t _resolution = 0;
  int _window_mode = 0;     // VideoSettings::WindowMode as an int
  sf::Text _title;
  std::vector<sf::Text> _texts; // rebuilt every frame (render queues pointers into it)

  void open(Page page);
  void update_root();
  void update_graphics();
  void update_controls(float dt);
  void build();
  sf::Text &add_text(const std::string &text, float x, float y, unsigned size, sf::Color colour, bool centred);
};

struct Scenes {
  static std::shared_ptr<MenuScene> menu;
  static std::shared_ptr<LevelScene> level;
  static std::shared_ptr<OptionsScene> options;
  // Switches to the level scene (or restarts it) with this level file.
  static void start_level(const std::string &path);
};
