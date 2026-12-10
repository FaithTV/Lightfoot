#pragma once

#include <SFML/Graphics.hpp>
#include <memory>
#include <string>
#include <vector>
#include <map>
#include <set>

class LevelSystem {
public:
 // Level file characters (one per tile, every row the same length):
 //   ' '      floor
 //   'w'      wall, blocks movement, sight and sound
 //   's'      where the thief starts (just one)
 //   'e'      exit
 //   'n'/'g'  guard
 //   '+'      waypoint with no label (spare points for searching)
 //   'A'-'Z'  labelled waypoint, used by route lines (see below)
 //   'l'      loot
 //   'd'      door
 //   'f'      fuse box (lights / cameras)
 //   'c'      security camera
 //   'o'      cover
 // Anything else loads as floor and prints a warning.
 //
 // After the grid there can be a metadata section, starting with a line that's
 // just "---". Every line after it is kept as text (get_metadata) for the game
 // to make sense of, like "route: A B C D". Blank lines and # comments are skipped.
 enum Tile { EMPTY, START, END, WALL, ENEMY, WAYPOINT, LOOT, DOOR, FUSEBOX, CAMERA, COVER };
 static void load_level(const std::string&,float tile_size=100.f);
 // Picks the biggest tile size that fits the whole level inside `area` (the
 // 1280x720 screen, say) and centres it there.
 static void fit_to(const sf::Vector2f &area, const sf::Vector2f &area_origin = {0.f, 0.f});
 static void render(sf::RenderWindow &window);
 static sf::Color get_color(Tile t);
 static void set_color(Tile t, sf::Color c);
 //Get Tile at grid coordinate
 static Tile get_tile(sf::Vector2i);
 //Get Screenspace coordinate of tile (its TOP-LEFT corner)
 static sf::Vector2f get_tile_position(sf::Vector2i);
 //Get Screenspace coordinate of the CENTRE of a tile
 static sf::Vector2f get_tile_centre(sf::Vector2i);
 // True for walls, closed doors and anything off the map. Use this for line of sight.
 static bool is_solid(sf::Vector2i);
 // True for walls and anything off the map. Doors don't count, since whoever's
 // walking the path can open them. Use this for A* for characters that open doors.
 static bool is_wall(sf::Vector2i);
 // Door state. All doors start closed when a level loads.
 static bool is_door_closed(sf::Vector2i);
 static void set_door_closed(sf::Vector2i, bool closed);
 //get the tile at screenspace pos
 static Tile get_tile_at(sf::Vector2f);
 // Get grid coordinate of a screenspace position (can be off the map)
 static sf::Vector2i get_tile_coord(sf::Vector2f);
 static float get_tile_size();
 //Screenspace offset of the whole level (applied to positions and rendering)
 static sf::Vector2f get_offset();
 static void set_offset(const sf::Vector2f &offset);
 static int get_height();
 static int get_width();
 //Centre of the START tile
 static sf::Vector2f get_start_position();
 // Labelled waypoints ('A'-'Z'). get_label throws if the level doesn't have that label.
 static bool has_label(char label);
 static sf::Vector2i get_label(char label);
 //Lines after the "---" separator
 static const std::vector<std::string> &get_metadata();
 static std::vector<sf::Vector2i> find_tiles(Tile);

protected:
 static std::unique_ptr<Tile[]> _tiles; //Internal array of tiles
 static int _width; //how many tiles wide is level
 static int _height; //how many tile high is level
 static sf::Vector2f _offset; //Screenspace offset of level, when rendered.
 static float _tile_size; //Screenspace size of each tile, when rendered.
 static std::map<Tile, sf::Color> _colors; //color to render each tile type
 static sf::Vector2i _start_coord;
 static std::map<char, sf::Vector2i> _labels;
 static std::vector<std::string> _metadata;
 static std::vector<bool> _door_closed; // per tile, only means anything for door tiles
 //array of sfml sprites of each tile
 static std::vector<std::unique_ptr<sf::RectangleShape>> _sprites;  
 //generate the _sprites array
 static void build_sprites();



private:
 LevelSystem() = delete;
 ~LevelSystem() = delete;
};
