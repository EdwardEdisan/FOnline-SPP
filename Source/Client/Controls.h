#pragma once

#include "Keyboard.h"
#include <algorithm>
#include <array>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

// Map gameplay input after KeyboardRemap, before native and script dispatch.
// Keep each modifier layer independent so rebinding F5 cannot move Shift+F5.
namespace Controls
{
    enum Layer { Plain, Shift, Ctrl, Alt, Layers };
    struct Key { uint8 code; const char* name; const char* action; };
    inline constexpr Key keys[] = {
        { DIK_I, "I", "Inventory" }, { DIK_C, "C", "Character" }, { DIK_P, "P", "Pip-Boy" },
        { DIK_U, "U", "Fix-Boy" }, { DIK_TAB, "Tab", "Minimap" }, { DIK_Y, "Y", "Skills" },
        { DIK_O, "O", "Game menu" }, { DIK_SPACE, "Space", "Pause / end turn" },
        { DIK_F5, "F5", "Quick save (solo)" }, { DIK_F9, "F9", "Quick load (solo)" },
        { DIK_A, "A", "Attack" }, { DIK_B, "B", "Switch hands" }, { DIK_N, "N", "Next attack mode" },
        { DIK_G, "G", "Pick up item" }, { DIK_W, "W", "Highlight items / condition" },
        { DIK_Q, "Q", "Look cursor" }, { DIK_M, "M", "Move cursor" }, { DIK_T, "T", "Show groups" },
        { DIK_Z, "Z", "Zoom (hold)" }, { DIK_HOME, "Home", "Center camera" },
        { DIK_SCROLL, "Scroll Lock", "Follow character" }, { DIK_SLASH, "/", "Show time" },
        { DIK_COMMA, ",", "Rotate clockwise" }, { DIK_PERIOD, ".", "Rotate counterclockwise" },
        { DIK_LBRACKET, "[", "Sight range" }, { DIK_RBRACKET, "]", "Weapon range" },
        { DIK_1, "1", "Sneak" }, { DIK_2, "2", "Lockpick" }, { DIK_3, "3", "Steal" },
        { DIK_4, "4", "Traps" }, { DIK_5, "5", "First aid" }, { DIK_6, "6", "Doctor" },
        { DIK_7, "7", "Science" }, { DIK_8, "8", "Repair" },
        { DIK_F1, "F1", "Help" }, { DIK_F2, "F2", "Save log" }, { DIK_F3, "F3", "Screenshot" },
        { DIK_F4, "F4", "Toggle interface" }, { DIK_F6, "F6", "Player names" },
        { DIK_F7, "F7", "NPC awareness" }, { DIK_F8, "F8", "Mouse scrolling" },
        { DIK_F10, "F10", "Territory zones" }, { DIK_F11, "F11", "Window / territory messages" },
        { DIK_F12, "F12", "Minimize" },
        { DIK_D, "D", "" }, { DIK_E, "E", "" }, { DIK_F, "F", "" }, { DIK_H, "H", "" },
        { DIK_J, "J", "" }, { DIK_K, "K", "" }, { DIK_L, "L", "" }, { DIK_R, "R", "" },
        { DIK_S, "S", "" }, { DIK_V, "V", "" }, { DIK_X, "X", "" }, { DIK_9, "9", "" }, { DIK_0, "0", "" }
    };
    inline const char* Prefix( int layer )
    {
        constexpr const char* names[] = { "", "Shift+", "Ctrl+", "Alt+" };
        return names[layer];
    }
    inline std::string Name( int layer, uint8 code )
    {
        for( const auto& key : keys )
            if( key.code == code ) return std::string( Prefix( layer ) ) + key.name;
        return {};
    }
    inline bool Allowed( int layer, uint8 code )
    {
        if( layer < 0 || layer >= Layers || !code ) return false;
        if( layer == Alt && (code == DIK_F4 || code == DIK_TAB || code == DIK_SPACE) ) return false;
        if( layer == Ctrl && code == DIK_TAB ) return false;
        for( const auto& key : keys ) if( key.code == code ) return true;
        return false;
    }

    struct Action { int layer; uint8 code; std::string title; };
    using Layout = std::array<std::array<uint8, 256>, Layers>;
    inline Layout Defaults()
    {
        Layout layout {};
        for( auto& row : layout )
            for( int i = 0; i < 256; ++i ) row[i] = uint8( i );
        return layout;
    }

    // Each layer is a permutation. Never activate a partial or duplicate mapping.
    inline bool Read( Layout& layout )
    {
        std::ifstream file( "Controls.cfg" );
        if( !file ) return true;
        std::string version;
        if( !(file >> version) || version != "SPP1" ) return false;
        auto next = Defaults();
        int layer, physical, logical;
        while( file >> std::ws && file.peek() != EOF )
        {
            if( !(file >> layer >> physical >> logical) || physical <= 0 || physical > 255 || logical <= 0 || logical > 255 ||
                !Allowed( layer, uint8( physical ) ) || !Allowed( layer, uint8( logical ) ) ||
                next[layer][physical] != physical || physical == logical ) return false;
            next[layer][physical] = uint8( logical );
        }
        for( const auto& row : next )
        {
            bool used[256] {};
            for( auto value : row )
            {
                if( used[value] ) return false;
                used[value] = true;
            }
        }
        layout = next;
        return true;
    }
    inline bool invalid = false;
    inline Layout& Current()
    {
        static Layout layout = [] { auto value = Defaults(); invalid = !Read( value ); return value; }();
        return layout;
    }
    inline bool Save( const Layout& value )
    {
        std::ofstream file( "Controls.cfg.tmp", std::ios::trunc );
        if( !file ) return false;
        file << "SPP1\n";
        for( int layer = 0; layer < Layers; ++layer )
            for( const auto& key : keys )
                if( value[layer][key.code] != key.code )
                    file << layer << ' ' << int( key.code ) << ' ' << int( value[layer][key.code] ) << '\n';
        file.close();
        if( !file ) return false;
#ifdef FO_WINDOWS
        if( !MoveFileExW( L"Controls.cfg.tmp", L"Controls.cfg", MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH ) ) return false;
#else
        if( std::rename( "Controls.cfg.tmp", "Controls.cfg" ) != 0 ) return false;
#endif
        Current() = value;
        invalid = false;
        return true;
    }
    inline uint8 Physical( const Layout& value, int layer, uint8 code )
    {
        const auto& row = value[layer];
        return uint8( std::find( row.begin(), row.end(), code ) - row.begin() );
    }
    inline std::string Shortcut( uint8 code )
    {
        return Name( Plain, Physical( Current(), Plain, code ) );
    }

    inline std::string ScriptTitle( const std::string& name )
    {
        if( name.compare( 0, 7, "UseBind" ) == 0 ) return "Use item group " + name.substr( 7 );
        if( name == "SSOther" ) return "Super stimpak on target";
        if( name == "FASelf" ) return "First aid on self";
        if( name == "DocSelf" ) return "Doctor on self";
        if( name == "ToggleMsFov" ) return "Motion sensor range";
        if( name == "ToggleGuiImage" ) return "Interface overlay";
        if( name == "StopMove" ) return "Stop moving";
        if( name == "AimUncalled" ) return "Untargeted attack";
        std::string title;
        for( char c : name )
        {
            if( !title.empty() && c >= 'A' && c <= 'Z' )
            {
                title += ' ';
                c = char( c - 'A' + 'a' );
            }
            title += c;
        }
        return title;
    }

    inline std::vector<Action> Actions()
    {
        std::vector<Action> result;
        for( const auto& key : keys )
            if( *key.action ) result.push_back( { Plain, key.code, key.action } );
        result.push_back( { Shift, DIK_F5, "Message panel" } );
        result.push_back( { Shift, DIK_F9, "Player awareness" } );
        result.push_back( { Ctrl, DIK_SPACE, "End combat" } );
        result.push_back( { Ctrl, DIK_F1, "Legacy cursor" } );

        // Read the installed bindings, including user changes and item lists.
        std::ifstream file( "Client.cfg" );
        std::string line;
        bool bindings = false;
        while( std::getline( file, line ) )
        {
            if( line.empty() || line[0] == '#' || line[0] == ';' ) continue;
            if( line[0] == '[' ) { bindings = line.find( "[Bindings]" ) == 0; continue; }
            const auto eq = line.find( '=' );
            if( !bindings || eq == std::string::npos ) continue;
            std::string title = line.substr( 0, eq ), token;
            std::istringstream input( line.substr( eq + 1 ) );
            input >> token;
            const int layer = token == "Alt" ? Alt : token == "Ctrl" ? Ctrl : token == "Shift" ? Shift : Plain;
            if( layer != Plain ) input >> token;
            title = ScriptTitle( title );
            for( const auto& key : keys )
            {
                if( token != key.name || !Allowed( layer, key.code ) ) continue;
                auto it = std::find_if( result.begin(), result.end(), [&]( const Action& a ) { return a.layer == layer && a.code == key.code; } );
                if( it == result.end() ) result.push_back( { layer, key.code, title } );
                else it->title += " / " + title;
            }
        }
        return result;
    }
}
