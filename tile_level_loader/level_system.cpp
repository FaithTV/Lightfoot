#include "level_system.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>


std::unique_ptr<LevelSystem::Tile[]> LevelSystem::_tiles;
int LevelSystem::_width;
int LevelSystem::_height;
sf::Vector2f LevelSystem::_offset(0.0f, 0.0f);
sf::Vector2i LevelSystem::_start_coord(0, 0);
std::map<char, sf::Vector2i> LevelSystem::_labels;
std::vector<std::string> LevelSystem::_metadata;
std::vector<bool> LevelSystem::_door_closed;

float LevelSystem::_tile_size(100.f);
std::vector<std::unique_ptr<sf::RectangleShape>> LevelSystem::_sprites;

std::map<LevelSystem::Tile, sf::Color> LevelSystem::_colors{ {WALL, sf::Color::White}, {END, sf::Color::Red} };

int LevelSystem::get_height(){return _height;}
int LevelSystem::get_width(){return _width;}

sf::Color LevelSystem::get_color(LevelSystem::Tile t) {
    auto it = _colors.find(t);
    if (it == _colors.end()) {
        _colors[t] = sf::Color::Transparent;
    }
    return _colors[t];
}

void LevelSystem::set_color(LevelSystem::Tile t, sf::Color c) {
    _colors[t] = c;
}

void LevelSystem::load_level(const std::string& path, float tile_size) {
    _tile_size = tile_size;
    int w = 0, h = 0;
    std::string buffer;

    // Read the file in binary mode. In text mode Windows turns CRLF into LF as it
    // reads, so fewer bytes come in than tellg() said and the end of the buffer is
    // garbage. The parser just skips the CRs instead.
    std::ifstream f(path, std::ios::binary);
    if (f.good()) {
        f.seekg(0, std::ios::end);
        buffer.resize(f.tellg());
        f.seekg(0);
        f.read(&buffer[0], buffer.size());
        f.close();
    } else {
        throw std::string("Couldn't open level file: ") + path;
    }
    // Split off the metadata section if there is one: everything after a line
    // that's just "---". Skip blank lines and lines starting with #.
    _metadata.clear();
    _labels.clear();
    {
        size_t pos = 0;
        while (pos < buffer.size()) {
            size_t end = buffer.find('\n', pos);
            if (end == std::string::npos)
                end = buffer.size();
            std::string line = buffer.substr(pos, end - pos);
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            if (line == "---") {
                std::string meta = end < buffer.size() ? buffer.substr(end + 1) : "";
                buffer.resize(pos);
                size_t mpos = 0;
                while (mpos < meta.size()) {
                    size_t mend = meta.find('\n', mpos);
                    if (mend == std::string::npos)
                        mend = meta.size();
                    std::string mline = meta.substr(mpos, mend - mpos);
                    if (!mline.empty() && mline.back() == '\r')
                        mline.pop_back();
                    if (!mline.empty() && mline[0] != '#')
                        _metadata.push_back(mline);
                    mpos = mend + 1;
                }
                break;
            }
            pos = end + 1;
        }
    }

    // Ignore a newline at the very end, so files work with or without one.
    while (!buffer.empty() && (buffer.back() == '\n' || buffer.back() == '\r'))
        buffer.pop_back();
    buffer.push_back('\n');

    int x = 0; // column within the current row
    _start_coord = {0, 0};

    std::vector<Tile> temp_tiles;
    for (size_t i = 0; i < buffer.size(); ++i) {
        const char c = buffer[i];
        if (c == '\r')  // Windows line endings: skip the CR, the LF ends the row
            continue;
        if (c == '\n') {
            if (h == 0) {
                w = x;    // the first row decides the width
            } else if (x != w) {
                throw std::string("Level row ") + std::to_string(h + 1) +
                      " has " + std::to_string(x) + " tiles, expected " +
                      std::to_string(w) + ": " + path;
            }
            x = 0;
            h++;
            continue;
        }
        switch (c) {
        case 'w':
            temp_tiles.push_back(WALL);
            break;
        case 's':
            temp_tiles.push_back(START);
            _start_coord = {x, h};
            break;
        case 'e':
            temp_tiles.push_back(END);
            break;
        case ' ':
            temp_tiles.push_back(EMPTY);
            break;
        case '+':
            temp_tiles.push_back(WAYPOINT);
            break;
        case 'n':
        case 'g':
            temp_tiles.push_back(ENEMY);
            break;
        case 'l':
            temp_tiles.push_back(LOOT);
            break;
        case 'd':
            temp_tiles.push_back(DOOR);
            break;
        case 'f':
            temp_tiles.push_back(FUSEBOX);
            break;
        case 'c':
            temp_tiles.push_back(CAMERA);
            break;
        case 'o':
            temp_tiles.push_back(COVER);
            break;
        default:
            if (c >= 'A' && c <= 'Z') {
                // A labelled patrol waypoint, used by route lines.
                temp_tiles.push_back(WAYPOINT);
                if (_labels.count(c))
                    std::cerr << "Waypoint label '" << c << "' used twice in " << path
                              << ", keeping the first\n";
                else
                    _labels[c] = {x, h};
                break;
            }
            // Don't know this character, so treat it as floor to keep the grid the right shape.
            std::cerr << "Unknown tile '" << c << "' at (" << x << "," << h
                      << ") in " << path << ", treating as EMPTY\n";
            temp_tiles.push_back(EMPTY);
        }
        x++;
    }
    if (w == 0 || temp_tiles.size() != static_cast<size_t>(w * h)) {
        throw std::string("Can't parse level file: ") + path;
    }
    _tiles = std::make_unique<Tile[]>(w * h);
    _width = w; //set static class vars
    _height = h;
    std::copy(temp_tiles.begin(), temp_tiles.end(), &_tiles[0]);
    _door_closed.assign(w * h, true); // all doors start closed
    std::cout << "Level " << path << " Loaded. " << w << "x" << h << std::endl;
    build_sprites();
}

void LevelSystem::build_sprites() {
    _sprites.clear();
    for (int y = 0; y < LevelSystem::get_height(); ++y) {
        for (int x = 0; x < LevelSystem::get_width(); ++x) {
            std::unique_ptr<sf::RectangleShape> s = std::make_unique<sf::RectangleShape>();
            s->setPosition(get_tile_position({x, y}));
            s->setSize(sf::Vector2f(_tile_size, _tile_size));
            s->setFillColor(get_color(get_tile({x, y})));
            _sprites.push_back(move(s));
        }
    }
}

sf::Vector2f LevelSystem::get_tile_position(sf::Vector2i p) {
    return _offset + (sf::Vector2f(p.x, p.y) * _tile_size);
}

sf::Vector2i LevelSystem::get_tile_coord(sf::Vector2f v) {
    sf::Vector2f a = (v - _offset) / _tile_size;
    return sf::Vector2i(static_cast<int>(std::floor(a.x)), static_cast<int>(std::floor(a.y)));
}

float LevelSystem::get_tile_size() { return _tile_size; }

sf::Vector2f LevelSystem::get_offset() { return _offset; }

void LevelSystem::set_offset(const sf::Vector2f &offset) {
    _offset = offset;
    if (_tiles)
        build_sprites();
}

LevelSystem::Tile LevelSystem::get_tile(sf::Vector2i p) {
    if ((p.x >= _width || p.y >= _height) || (p.x < 0 || p.y < 0)) {
        return EMPTY;
    }
    Tile type = _tiles[(p.y * _width) + p.x];
    return type;
}

LevelSystem::Tile LevelSystem::get_tile_at(sf::Vector2f v) {
    // get_tile already gives EMPTY for anything off the map.
    return get_tile(get_tile_coord(v));
}

void LevelSystem::render(sf::RenderWindow &window) {
    for (int i = 0; i < _width * _height; ++i) {
        window.draw(*_sprites[i]);
    }
}

sf::Vector2f LevelSystem::get_start_position(){return get_tile_centre(_start_coord);}

bool LevelSystem::has_label(char label) { return _labels.count(label) > 0; }

sf::Vector2i LevelSystem::get_label(char label) {
    auto found = _labels.find(label);
    if (found == _labels.end())
        throw std::string("No waypoint labelled '") + label + "' in this level";
    return found->second;
}

const std::vector<std::string> &LevelSystem::get_metadata() { return _metadata; }

sf::Vector2f LevelSystem::get_tile_centre(sf::Vector2i p) {
    return get_tile_position(p) + sf::Vector2f(_tile_size, _tile_size) * 0.5f;
}

bool LevelSystem::is_wall(sf::Vector2i p) {
    if (p.x < 0 || p.y < 0 || p.x >= _width || p.y >= _height)
        return true;
    return _tiles[(p.y * _width) + p.x] == WALL;
}

bool LevelSystem::is_solid(sf::Vector2i p) {
    if (is_wall(p))
        return true;
    return is_door_closed(p);
}

bool LevelSystem::is_door_closed(sf::Vector2i p) {
    if (p.x < 0 || p.y < 0 || p.x >= _width || p.y >= _height)
        return false;
    const int i = p.y * _width + p.x;
    return _tiles[i] == DOOR && _door_closed[i];
}

void LevelSystem::set_door_closed(sf::Vector2i p, bool closed) {
    if (p.x < 0 || p.y < 0 || p.x >= _width || p.y >= _height)
        return;
    _door_closed[p.y * _width + p.x] = closed;
}

void LevelSystem::fit_to(const sf::Vector2f &area, const sf::Vector2f &area_origin) {
    if (_width <= 0 || _height <= 0)
        return;
    _tile_size = std::floor(std::min(area.x / _width, area.y / _height));
    const sf::Vector2f level_size(_width * _tile_size, _height * _tile_size);
    _offset = area_origin + (area - level_size) * 0.5f;
    _offset = {std::floor(_offset.x), std::floor(_offset.y)};
    build_sprites();
}

std::vector<sf::Vector2i> LevelSystem::find_tiles(LevelSystem::Tile type) {
    auto v = std::vector<sf::Vector2i>();
    for (int i = 0; i < _width * _height; ++i) {
        if (_tiles[i] == type) {
            v.push_back({i % _width, i / _width});
        }
    }

    return v;
}
