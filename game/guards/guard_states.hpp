#pragma once
#include "hearing_cmp.hpp"
#include "state_machine.hpp"
#include <SFML/System/Vector2.hpp>
#include <memory>
#include <vector>

// The guard's brain. There are six states, added by name in Guards::create:
//   "patrol", "suspicious", "investigate", "search", "chase", "return"
//
// Every state except chase first checks the senses, in this order (sight wins
// over hearing):
//   meter full          -> chase
//   thief in the cone   -> suspicious (or keep looking if it already is)
//   heard something     -> investigate (or head for the newer noise). A guard's
//                          shout beats any other noise and gets answered at a
//                          run. Coins stop working once a guard is fed up with them.
//
// After that, each state has its own way out:
//   patrol       just keeps walking its route
//   suspicious   -> return   lost sight of the thief, stepped forward to check
//                            (guard_peek_distance), then saw nothing for
//                            guard_suspicious_linger
//   investigate  -> return   looked around where the noise was, found nothing
//   chase        -> search   lost sight for guard_lose_sight_time at the spot it
//                            predicted (guard_chase_predict past the last sighting,
//                            the way the thief was going), or guard_chase_give_up
//                            anywhere. Ignores noises.
//   search       -> return   spun round on the spot and saw nobody
//   return       -> patrol   back at the nearest waypoint of its route
//
// Suspicious and chasing guards can also sense a thief who's very close
// (guard_close_range) even outside the cone, and turn faster the closer you
// are, so you can't just circle round behind them.

// Patrol: walk the route's waypoints in a loop, stopping for a moment at each.
// A guard with no route stands at its post instead, facing `facings[0]`; with
// several facings it turns to the next one every guard_sentry_turn_interval.
class PatrolState : public State {
public:
  PatrolState(std::vector<sf::Vector2i> route, std::vector<float> facings);
  void enter(Entity *owner) override;
  void execute(Entity *owner, const float &dt) override;
  // Which waypoint to go to next (Return sets this to the closest one).
  void set_index(size_t index) { _index = _route.empty() ? 0 : index % _route.size(); }

private:
  std::vector<sf::Vector2i> _route;
  std::vector<float> _facings; // radians, where a guard with no route looks (in turn)
  size_t _facing = 0;          // which of them it's looking at now
  float _turn_timer = 0.f;     // time until it turns to the next one
  size_t _index = 0;
  bool _waiting = false;
  float _wait_timer = 0.f;

  void go_to(Entity *owner, const sf::Vector2i &cell);
};

// Suspicious: stop and turn to look at where the thief was seen (faster while
// they're actually in view). If they duck back out of sight, take a careful step
// or two towards where they vanished to check. Goes back to its route if it
// doesn't see them again for a while.
class SuspiciousState : public State {
public:
  void enter(Entity *owner) override;
  void execute(Entity *owner, const float &dt) override;

private:
  float _calm_timer = 0.f;
  bool _had_sight = false; // saw the thief last frame
  bool _peeking = false;   // stepping forward to check
};

// Investigate: walk over to where a noise came from, stand there and look
// left and right for a bit, then go back to the route. If the noise was another
// guard shouting, it runs instead, straight to where the thief was seen.
// A trip that turns up nothing makes the guard a bit more tired of that kind of
// noise (distraction fatigue).
class InvestigateState : public State {
public:
  void enter(Entity *owner) override;
  void execute(Entity *owner, const float &dt) override;

private:
  sf::Vector2f _target;
  bool _looking = false;
  float _look_timer = 0.f;
  float _look_heading = 0.f; // rotation when it arrived, the looking around swings either side of this
  NoiseKind _kind = NoiseKind::Footstep; // what it's checking out, so we know what to get tired of
  bool _urgent = false;  // answering a shout, so run

  void head_for(Entity *owner, const HearingComponent::Heard &noise);
};

// Chase: run at the last place the thief was seen, re-planning a few times a
// second. If it loses them for long enough it switches to search. It shouts for
// help as soon as it starts, and again every guard_alert_interval while it can
// still see the thief.
class ChaseState : public State {
public:
  void enter(Entity *owner) override;
  void execute(Entity *owner, const float &dt) override;
  void exit(Entity *owner) override; // puts the normal walking turn speed back

private:
  float _repath_timer = 0.f;
  float _unseen_timer = 0.f;
  float _shout_timer = 0.f;
  bool _had_sight = false;
  sf::Vector2f _target; // where it's running: the thief, or where they were probably going
};

// Search: stop where the thief was lost and spin round on the spot,
// turning first towards the way they were heading. If it spots them it goes
// suspicious or chases as usual, otherwise it gives up and returns.
class SearchState : public State {
public:
  void enter(Entity *owner) override;
  void execute(Entity *owner, const float &dt) override;

private:
  float _turned = 0.f;    // radians spun so far
  float _direction = 1.f; // +1 is clockwise on screen, -1 anticlockwise
};

class PatrolState;

// Return: walk back to the nearest waypoint on the route (or to the spawn tile
// for a guard without one) and carry on patrolling from there.
class ReturnState : public State {
public:
  ReturnState(std::vector<sf::Vector2i> route, sf::Vector2i post, std::shared_ptr<PatrolState> patrol);
  void enter(Entity *owner) override;
  void execute(Entity *owner, const float &dt) override;

private:
  std::vector<sf::Vector2i> _route;
  sf::Vector2i _post;
  std::shared_ptr<PatrolState> _patrol;
};

// Used by all the states to walk somewhere: 8-direction A* from the guard's
// tile to `cell`, smoothed so it walks in straight lines at any angle, then
// handed to the legs. Returns false if there's no way there.
bool guard_path_to(Entity *owner, const sf::Vector2i &cell);

// Path smoothing by string pulling: only keeps the cells where the path
// actually has to bend, checking each straight bit is wide enough for a body
// of `radius` pixels. `from` is where the walker is now.
std::vector<sf::Vector2i> smooth_path(const sf::Vector2f &from, const std::vector<sf::Vector2i> &path,
                                      float radius);

// Turn the guard a bit towards `point` (one frame's worth). Big turns start
// fast and slow down as it lines up, and it never goes over guard_turn_speed.
// `boost` speeds both up (used when the thief is close). Returns true once
// it's more or less facing the point.
bool turn_towards(Entity *owner, const sf::Vector2f &point, float dt, float boost = 1.f);
