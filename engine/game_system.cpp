#include <algorithm>
#include <cmath>
#include <iostream>
#include "game_system.hpp"
#include "input.hpp"
#include "physics.hpp"
#include "renderer.hpp"

std::shared_ptr<Scene> GameSystem::_active_scene;
std::shared_ptr<Scene> GameSystem::_pending_scene;
bool GameSystem::_reload_requested = false;
bool GameSystem::_quit_requested = false;
bool GameSystem::_physics_enabled = false;
bool GameSystem::_physics_paused = false;
float GameSystem::_physics_accumulator = 0.f;
VideoSettings GameSystem::_video;
bool GameSystem::_video_set = false;
bool GameSystem::_video_pending = false;
std::string GameSystem::_title;
unsigned GameSystem::_frame_limit = 0;
sf::VideoMode GameSystem::_desktop;

sf::VideoMode GameSystem::get_desktop_mode() {
  if (_desktop.width == 0)
    _desktop = sf::VideoMode::getDesktopMode();
  return _desktop;
}

void GameSystem::set_video(const VideoSettings &video) {
  _video = video;
  _video_set = true;
  _video_pending = true; // only matters once the window exists
}

void GameSystem::_create_window(sf::RenderWindow &window) {
  const sf::VideoMode desktop = get_desktop_mode();
  switch (_video.mode) {
  case VideoSettings::WindowMode::Fullscreen: {
    sf::VideoMode mode(_video.width, _video.height, desktop.bitsPerPixel);
    if (!mode.isValid())
      mode = desktop; // the screen can't do that size full screen
    window.create(mode, _title, sf::Style::Fullscreen);
    break;
  }
  case VideoSettings::WindowMode::Borderless:
    window.create(desktop, _title, sf::Style::None);
    window.setPosition({0, 0});
    break;
  case VideoSettings::WindowMode::Windowed:
  default: {
    // Keep it smaller than the desktop so the title bar stays on screen.
    const unsigned w = std::min(_video.width, desktop.width);
    const unsigned h = std::min(_video.height, desktop.height > 80 ? desktop.height - 80 : desktop.height);
    window.create(sf::VideoMode(w, h), _title, sf::Style::Default);
    window.setPosition({static_cast<int>(desktop.width - w) / 2, static_cast<int>(desktop.height - h) / 2});
    break;
  }
  }
  // Cap the frame rate rather than sleeping a fixed amount on top of every frame.
  if (_frame_limit > 0)
    window.setFramerateLimit(_frame_limit);
  // One KeyPressed event per actual press, so Input::key_pressed gives a clean edge.
  window.setKeyRepeatEnabled(false);
  Renderer::on_resize(window.getSize().x, window.getSize().y);
  Input::release_all(); // nothing carries over into the new window
}

void GameSystem::start(unsigned int width, unsigned int height,
                      const std::string& name, const float &time_step,
                      bool physics_enabled){
  _physics_enabled = physics_enabled;
  _quit_requested = false;
  _title = name;
  get_desktop_mode(); // remember it before anything goes full screen
  _frame_limit = time_step > 0.f ? static_cast<unsigned int>(std::round(1.f / time_step)) : 0;
  if (!_video_set) {
    _video.width = width;
    _video.height = height;
  }
  sf::RenderWindow window;
  Renderer::initialise(window, sf::Vector2f(static_cast<float>(width), static_cast<float>(height)));
  _create_window(window);
  _video_pending = false;
  _init();
  sf::Clock clock;
  sf::Event event;
  while(window.isOpen()){
    if (_video_pending) {
      _video_pending = false;
      _create_window(window);
    }
    _apply_pending_scene();

    // Clamp dt so a long stall (dragging the window, a breakpoint) doesn't blow up the sim.
    float dt = std::min(clock.restart().asSeconds(), 0.25f);
    Input::begin_frame();
    while (window.pollEvent(event)) {
      Input::handle_event(event);
      if (event.type == sf::Event::Closed) {
        window.close();
      } else if (event.type == sf::Event::Resized) {
        Renderer::on_resize(event.size.width, event.size.height);
      }
    }
    Input::poll_gamepad();
    if (!window.isOpen())
      break;
    window.clear();
    _update(dt);
    _render();
    window.display();
    if (_quit_requested)
      window.close();
  }
  clean();
}

void GameSystem::set_active_scene(const std::shared_ptr<Scene> &act_sc){
  _pending_scene = act_sc;
  _reload_requested = false;
}

void GameSystem::reload_active_scene(){
  _reload_requested = true;
}

void GameSystem::quit(){
  _quit_requested = true;
}

void GameSystem::_apply_pending_scene(){
  std::shared_ptr<Scene> next;
  if (_pending_scene && _pending_scene != _active_scene) {
    next = _pending_scene;
  } else if (_reload_requested && _active_scene) {
    next = _active_scene;
  }
  _pending_scene.reset();
  _reload_requested = false;
  if (!next)
    return;

  if (_active_scene)
    _active_scene->unload();
  // A fresh physics world for every scene, so nothing the old one left behind survives.
  if (_physics_enabled)
    Physics::initialise();
  _physics_accumulator = 0.f;
  _physics_paused = false;
  _active_scene = next;
  _active_scene->load();
}

void GameSystem::_init() {
  if (_physics_enabled)
    Physics::initialise();
  _physics_accumulator = 0.f;
}

void GameSystem::clean(){
  // Unload while the physics world still exists, so components can destroy their
  // bodies properly.
  if (_active_scene)
    _active_scene->unload();
  _active_scene.reset();
  _pending_scene.reset();
  if (_physics_enabled)
    Physics::shutdown();
  Renderer::shutdown();
}

void GameSystem::reset(){
  _physics_accumulator = 0.f;
}

void GameSystem::_update(const float &dt){
  if (_active_scene)
    _active_scene->update(dt);
  if(_physics_enabled && !_physics_paused){
    // Physics runs at a fixed step, separate from the frame rate.
    _physics_accumulator += dt;
    while (_physics_accumulator >= Physics::time_step) {
      Physics::update(Physics::time_step);
      _physics_accumulator -= Physics::time_step;
    }
  }
  Renderer::update(dt);
}

void GameSystem::_render(){
  if (_active_scene)
    _active_scene->render();
  Renderer::render();
}

void Scene::update(const float &dt){
  _entities.update(dt);
}

void Scene::render(){
  _entities.render();
}

void Scene::unload(){
  _entities.list.clear();
}

const std::shared_ptr<Entity> &Scene::make_entity(){
  std::shared_ptr<Entity> entity = std::make_shared<Entity>();
  _entities.list.push_back(entity);
  return _entities.list.back();
}
