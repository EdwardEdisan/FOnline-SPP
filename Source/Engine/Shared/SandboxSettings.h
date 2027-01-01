#pragma once

#include <filesystem>
#include <fstream>
#include <string>

namespace Sandbox
{
    constexpr unsigned MaxSeconds = 4294967;
    struct Autosave
    {
        unsigned interval = 600, autoKeep = 3, quickKeep = 3, transitions = 1;

        bool Valid() const { return interval <= 86400 && autoKeep <= 100 && quickKeep <= 100 && transitions <= 1; }
        bool operator==( const Autosave& other ) const
        {
            return interval == other.interval && autoKeep == other.autoKeep &&
                   quickKeep == other.quickKeep && transitions == other.transitions;
        }
    };

    struct Rules
    {
        bool turnBased = true;
        unsigned seconds = 0;
    };

    constexpr const char* modeLabel = "Combat mode";
    constexpr const char* limitLabel = "Multiplayer turn limit";

    inline bool ParseSeconds( const std::string& text, unsigned& seconds )
    {
        if( text.empty() || text.size() > 10 || text.find_first_not_of( "0123456789" ) != std::string::npos )
            return false;
        const auto value = std::stoull( text );
        if( value > MaxSeconds ) return false; // Must fit a 32-bit millisecond interval.
        seconds = static_cast<unsigned>( value );
        return true;
    }

    inline std::string Encode( const Rules& rules )
    {
        return std::string( "Schema=1\nCombatMode=" ) + (rules.turnBased ? "TurnBased" : "RealTime") +
               "\nMultiplayerTurnSeconds=" + std::to_string( rules.seconds ) + "\n";
    }

    inline bool Load( const std::filesystem::path& root, Rules& result )
    {
        const auto path = root / "sandbox.cfg";
        std::error_code error;
        if( !std::filesystem::exists( path, error ) )
        {
            result = {};
            return !error;
        }
        std::ifstream file( path );
        std::string schema, mode, limit, extra;
        const std::string prefix = "MultiplayerTurnSeconds=";
        if( !std::getline( file, schema ) || schema != "Schema=1" ||
            !std::getline( file, mode ) || (mode != "CombatMode=TurnBased" && mode != "CombatMode=RealTime") ||
            !std::getline( file, limit ) || limit.compare( 0, prefix.size(), prefix ) ||
            std::getline( file, extra ) || file.bad() || !ParseSeconds( limit.substr( prefix.size() ), result.seconds ) )
            return false;
        result.turnBased = mode == "CombatMode=TurnBased";
        return true;
    }
}
