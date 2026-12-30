#pragma once

#include <string>
#include <vector>
#include "SandboxSettings.h"

namespace LocalSession
{
    struct World
    {
        std::string id, name, saved, problem;
        long long lastSave = 0;
    };

    enum class State { Menu, Starting, Playing, Saving };
    extern bool enabled;
    extern State state;
    extern std::vector<World> worlds;
    extern std::string message;
    extern int port;

    extern bool liveEditor;
    bool CanEdit();
    bool Applying();
    Sandbox::Rules CurrentRules();
    void RequestRules( const Sandbox::Rules& rules );
    bool Prepare();
    void Refresh();
    std::string Create( const std::string& name, const Sandbox::Rules& rules );
    bool ReadRules( const World& world, Sandbox::Rules& rules );
    bool SaveRules( const World& world, const Sandbox::Rules& rules );
    void Archive( const World& world );
    void Start( const World& world );
    void Stop();
    void Poll();
    void Finish();
}
