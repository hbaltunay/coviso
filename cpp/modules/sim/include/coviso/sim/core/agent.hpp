#pragma once

#include <iostream>
#include <memory>

#include "coviso/detect/core.hpp"

struct AgentInfo {
    std::string name;
    Detection detection;
};

class Task;

class Agent {
private:
    std::string name_;
    int agentId_;
    AgentInfo agentInfo_;
    Task* task_;

    
public:
    Agent(std::string name, int agentId, Task* task);

    Detection run();
};