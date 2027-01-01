#pragma once

#include <string>
#include <vector>
#include "SandboxSettings.h"
#include "RestOptions.h"

namespace LocalSession
{
    struct World
    {
        std::string id, name, saved, problem;
        long long lastSave = 0;
    };

    enum class State { Menu, Starting, Playing, Saving, Restoring };
    extern bool enabled;
    extern State state;
    extern std::vector<World> worlds;
    extern std::string message;
    extern int port;

    extern bool liveEditor, confirmEnd;
    bool RequestHostExit();
    bool CanEdit();
    int RestState();
    int RestElapsed();
    void RequestRest( int option );
    void CancelRest();
    extern bool manualPause, pauseInventory, pauseFocus;
    bool UpdatePause( bool playing, bool menu, bool dialogue, bool inventory, bool focused );
    void TogglePauseOption( bool inventory );
    void RequestWorldSave( bool quick = false, const std::string& title = {}, const std::string& target = {} );
    void RequestDelete( const std::string& target );
    struct Slot
    {
        std::string id, title, type, date;
        long long stamp;
    };
    std::vector<Slot> Browse( const World* world = nullptr );
    bool LoadFromMenu( const World& world, const std::string& slot );
    extern std::string quickLoad, quickNotice;
    std::vector<std::string> Slots();
    bool RequestLoad( const std::string& slot );
    bool TakeReconnect();
    bool Applying();
    Sandbox::Autosave CurrentAutosave();
    void RequestAutosave( const Sandbox::Autosave& value );
    Sandbox::Rules CurrentRules();
    void RequestRules( const Sandbox::Rules& rules );
    extern bool guest, checkJoin;
    int JoinPort( const std::string& host, const std::string& number );
    bool Join( const std::string& host, const std::string& number );
    bool GuestRunning();
    bool Prepare();
    void Refresh();
    std::string Create( const std::string& name, const Sandbox::Rules& rules, const Sandbox::Autosave& policy = {} );
    bool ReadRules( const World& world, Sandbox::Rules& rules, Sandbox::Autosave* policy = nullptr );
    bool SaveRules( const World& world, const Sandbox::Rules& rules, const Sandbox::Autosave* policy = nullptr );
    void Archive( const World& world );
    void Start( const World& world, const std::string& lanGuest = {} );
    void Stop();
    void Poll();
    void Finish();
}
