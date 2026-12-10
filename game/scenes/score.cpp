#include "score.hpp"
#include "game_parameters.hpp"
#include "platform.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>

using param = Parameters;

namespace {
const char *file_name = "scores.cfg"; // in %APPDATA%/Lightfoot (see Platform::save_file)
std::map<std::string, Score::Best> bests;
bool loaded = false;

void load() {
  if (loaded)
    return;
  loaded = true;
  std::ifstream in(Platform::save_file(file_name));
  std::string line;
  while (std::getline(in, line)) {
    if (!line.empty() && line.back() == '\r')
      line.pop_back();
    const size_t eq = line.find('=');
    if (line.empty() || line[0] == '#' || eq == std::string::npos)
      continue;
    Score::Best b;
    std::istringstream values(line.substr(eq + 1));
    if (values >> b.points >> b.time >> b.rating)
      bests[line.substr(0, eq)] = b;
  }
}

void save() {
  std::ofstream out(Platform::save_file(file_name));
  if (!out) {
    std::cerr << "Couldn't save " << file_name << "\n";
    return;
  }
  out << "# Lightfoot best scores: level=points seconds rating. Delete to reset.\n";
  for (const auto &[path, b] : bests)
    out << path << "=" << b.points << " " << b.time << " " << b.rating << "\n";
}
}

Score::Result Score::rate(const Run &run, float par) {
  const float time_points = std::clamp((par - run.time) * param::score_time_bonus, -param::score_time_cap,
                                       param::score_time_cap);
  const float total = param::score_base - run.suspicions * param::score_suspicion_cost -
                      run.alarms * param::score_alarm_cost + time_points;
  Result r;
  r.points = std::max(0, static_cast<int>(std::lround(total)));
  if (r.points >= param::score_rating_s && run.alarms == 0) r.rating = "S";
  else if (r.points >= param::score_rating_a) r.rating = "A";
  else if (r.points >= param::score_rating_b) r.rating = "B";
  else if (r.points >= param::score_rating_c) r.rating = "C";
  else r.rating = "D";
  return r;
}

Score::Best Score::best(const std::string &level_path) {
  load();
  auto it = bests.find(level_path);
  return it == bests.end() ? Best{} : it->second;
}

bool Score::record(const std::string &level_path, const Run &run, const Result &result) {
  load();
  Best &b = bests[level_path];
  if (b.points >= 0 && result.points <= b.points)
    return false;
  b = {result.points, run.time, result.rating};
  save();
  return true;
}

std::string Score::time_text(float seconds) {
  const int s = std::max(0, static_cast<int>(seconds));
  std::ostringstream out;
  out << s / 60 << ":" << (s % 60 < 10 ? "0" : "") << s % 60;
  return out.str();
}
