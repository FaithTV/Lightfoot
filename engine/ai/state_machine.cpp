#include "state_machine.hpp"
#include <iostream>

StateMachineComponent::StateMachineComponent(Entity *p) : Component(p), _current_state(nullptr) { }

void StateMachineComponent::update(const float &dt)
{
    if (_current_state != nullptr){
        _current_state->execute(_parent, dt);
    }
}

void StateMachineComponent::add_state(const std::string &name, std::shared_ptr<State> state)
{
    _states[name] = state;
}

std::shared_ptr<State> StateMachineComponent::get_state(const std::string &name) const
{
    auto found = _states.find(name);
    if (found != _states.end()) {
        return found->second;
    } else {
        return nullptr;
    }
}

void StateMachineComponent::remove_state(const std::string &name)
{
    if (name == _current_state_name) {
        if (_current_state) _current_state->exit(_parent);
        _current_state = nullptr;
        _current_state_name.clear();
    }
    _states.erase(name);
}

void StateMachineComponent::change_state(const std::string &name)
{
    if (_current_state != nullptr && name == _current_state_name)
        return;
    auto found = _states.find(name);
    if (found == _states.end()) {
        std::cerr << "StateMachineComponent: unknown state '" << name << "'\n";
        return;
    }
    if (_current_state)
        _current_state->exit(_parent);
    _current_state = found->second;
    _current_state_name = name;
    _current_state->enter(_parent);
}
