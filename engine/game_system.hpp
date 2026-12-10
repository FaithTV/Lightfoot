#pragma once
#include <memory>
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>
#include "ecm.hpp"

class Scene;//forward definition

// How the window should look. The game always draws at its logical size and
// gets scaled into whatever this gives.
struct VideoSettings {
    enum class WindowMode { Windowed, Fullscreen, Borderless };
    unsigned width = 1280, height = 720; // ignored for Borderless (uses the desktop)
    WindowMode mode = WindowMode::Windowed;
};

class GameSystem{
public:
    // Opens the window and runs the game loop until quit() or the window closes.
    // width/height is the logical resolution: the game always draws at that size
    // and the window letterboxes it when resized. time_step caps the frame rate
    // (1/60.f, say). With physics_enabled, the Box2D world gets made here, stepped
    // at Physics::time_step whatever the frame rate is, and made fresh on every
    // scene change so no bodies leak from one scene into the next.
    static void start(unsigned int width, unsigned int height,
                      const std::string& name, const float& time_step,
                      bool physics_enabled = false);
    static void clean();
    static void reset();

    // Asks to change scene. It happens at the start of the next frame: the old
    // scene gets unload()ed, then the new one load()ed. Fine to call from inside a
    // scene's update(), or before start(). Switching to the scene that's already
    // active does nothing, use reload_active_scene() to restart it.
    static void set_active_scene(const std::shared_ptr<Scene>& act_sc);
    // Unloads and reloads the current scene at the start of next frame.
    static void reload_active_scene();
    static std::shared_ptr<Scene> &get_active_scene(){return _active_scene;}

    // Closes the window once this frame is done.
    static void quit();
    // Window size and mode. Called before start() it decides how the window
    // opens; after that the window gets rebuilt at the start of the next frame.
    // A size the screen can't do falls back to something that fits.
    static void set_video(const VideoSettings &video);
    static const VideoSettings &get_video() { return _video; }
    // The desktop's real size, remembered when the game starts (while a game
    // is full screen, SFML reports the full screen size instead).
    static sf::VideoMode get_desktop_mode();

    // Pause or resume the physics (for a pause menu, say).
    static void set_physics_paused(bool paused) { _physics_paused = paused; }
    static bool is_physics_paused() { return _physics_paused; }

private:
    static void _init();
    static void _apply_pending_scene();
    static void _update(const float &dt);
    static void _render();
    static std::shared_ptr<Scene> _active_scene;
    static std::shared_ptr<Scene> _pending_scene;
    static bool _reload_requested;
    static bool _quit_requested;
    static bool _physics_enabled;
    static bool _physics_paused;
    static float _physics_accumulator;
    static VideoSettings _video;
    static bool _video_set;
    static bool _video_pending;
    static std::string _title;
    static unsigned _frame_limit;
    static sf::VideoMode _desktop;
    static void _create_window(sf::RenderWindow &window);
};

class Scene {
public:
  Scene() = default;

  virtual ~Scene() = default;
  // The default versions go through the EntityManager, so set_for_delete,
  // set_alive and set_visible all still work.
  virtual void update(const float &dt);
  virtual void render();
  // Build the scene. GameSystem calls this when the scene becomes active.
  virtual void load() = 0;
  // Tear the scene down. GameSystem calls this when another scene takes over.
  // If you override it, call Scene::unload() to clear the entities.
  virtual void unload();

  const std::shared_ptr<Entity> &make_entity();

  std::vector<std::shared_ptr<Entity>> &get_entities(){return _entities.list;}

protected:
  EntityManager _entities;
};
