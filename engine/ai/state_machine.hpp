#pragma once
#include <memory>
#include <string>
#include <unordered_map>
#include "ecm.hpp"

// One behaviour state. Override execute(), enter() and exit() are optional.
class State
{
public:
    virtual ~State() = default;
    virtual void enter(Entity*) {}
    virtual void execute(Entity*, const float &) = 0;
    virtual void exit(Entity*) {}
};


// State machine: holds named states and runs the current one each update.
class StateMachineComponent : public Component
{
private:
    std::unordered_map<std::string, std::shared_ptr<State>> _states;
    std::shared_ptr<State> _current_state;
    std::string _current_state_name = "";
public:
    StateMachineComponent() = delete;
    explicit StateMachineComponent(Entity *p);

    void update(const float &) override;
    void render() override { }
    void add_state(const std::string&, std::shared_ptr<State>);
    std::shared_ptr<State> get_state(const std::string&) const;
    void remove_state(const std::string&);
    // Switches state, calling exit() on the old one and enter() on the new one.
    // Switching to the state it's already in does nothing, so it's fine to call
    // every frame.
    void change_state(const std::string&);
    const std::string& current_state() const {return _current_state_name; }
};
