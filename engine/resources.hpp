#pragma once
#include <map>
#include <memory>
#include <stdexcept>
#include <string>

// Loads each asset once and shares it. Works with any SFML type that has
// loadFromFile (sf::Font, sf::Texture, sf::SoundBuffer, sf::Image, sf::Shader...):
//
//   auto font = Resources::get<sf::Font>("resources/fonts/RobotoMono-Regular.ttf");
//
// Paths are relative to the bin folder, which is where CMake copies resources/.
// sf::Music streams from disk, so open that directly instead of caching it.
namespace Resources {

template <typename T>
std::shared_ptr<T> get(const std::string &path) {
  static std::map<std::string, std::shared_ptr<T>> cache;
  auto found = cache.find(path);
  if (found != cache.end())
    return found->second;
  auto asset = std::make_shared<T>();
  if (!asset->loadFromFile(path))
    throw std::runtime_error("Couldn't load resource: " + path);
  cache[path] = asset;
  return asset;
}

} // namespace Resources
