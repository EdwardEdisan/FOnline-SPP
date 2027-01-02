#pragma once

#include "LiveSandbox.h"
#include "WorldTime.h"
#include <atomic>

// Only the private logic worker owns a rest. The main thread publishes
// the channel after startup and unmaps it after the worker exits.
namespace Rest
{
    inline std::atomic<Sandbox::Exchange*> channel { nullptr };
    constexpr uint Period = 3 * 3600;
    // Script parameter indices from Scripts/Shared/_defines.fos.
    constexpr uint Master = 933, NoHeal = 526;

    constexpr int PoisonEvent = 1; // CTE_POISON

    // Mirror cte_Poison in Scripts/Server/poison.fos, which reduces the level first.
    inline int PoisonDamage( int level )
    {
        return level > 0 ? std::max( 0, level - 2 ) / 3 + 1 : 0;
    }

    struct Member
    {
        Critter* actor;
        int hp, poison;
        uint credit;
        std::string key;
    };

    struct Session
    {
        uint owner = 0, location = 0, elapsed = 0, duration = 0;
        int option = 0;
        ULONGLONG next = 0;
        std::vector<Member> members;

        bool Safe( Client* player, bool start, Critter* poisonTick = nullptr )
        {
            if( !player || player->IsNotValid || !player->IsOnline() || !player->IsLife() ||
                player->IsTalking() || player->GetParam( TO_BATTLE ) || player->GameState != STATE_PLAYING ) return false;
            CrVec nearby;
            if( player->GetMap() )
            {
                Map* map = MapMngr.GetMap( player->GetMap(), false );
                if( !map || map->IsTurnBasedOn ) return false;
                map->GetCritters( nearby, false );
            }
            else
            {
                auto* group = player->GroupMove;
                if( !group || group->Rule != player || group->IsMoving() || group->EncounterDescriptor ) return false;
                nearby = group->CritMove;
            }

            if( start )
            {
                owner = player->GetId();
                location = player->GetMap();
                members.clear();
            }
            if( owner != player->GetId() || location != player->GetMap() ) return false;
            size_t present = 0;
            for( Critter* cr : nearby )
            {
                if( cr->IsNotValid || cr->IsDead() ) continue;
                if( cr != player && (cr->IsPlayer() || (uint)cr->Data.Params[Master] != owner) )
                {
                    if( cr->CheckEnemyInStack( owner ) || player->CheckEnemyInStack( cr->GetId() ) ) return false;
                    continue;
                }
                if( cr->GetParam( TO_BATTLE ) ) return false;
                ++present;
                const int hp = cr->GetParam( ST_CURRENT_HP );
                const int poison = cr->GetParam( ST_POISONING_LEVEL );
                if( poison > 0 && hp <= 5 + PoisonDamage( poison ) ) return false;
                if( start )
                {
                    Member m { cr, hp, poison, 0, "rest.seconds." + std::to_string( cr->GetId() ) };
                    SCOPE_LOCK( FOServer::AnyDataLocker );
                    auto it = FOServer::AnyData.find( m.key );
                    if( it != FOServer::AnyData.end() && it->second.size() == sizeof(uint) )
                        memcpy( &m.credit, it->second.data(), sizeof(uint) );
                    m.credit %= Period;
                    members.push_back( m );
                }
                else
                {
                    auto it = std::find_if( members.begin(), members.end(), [cr]( const Member& m ) { return m.actor == cr; } );
                    if( it == members.end() ) return false;
                    if( hp < it->hp && (cr != poisonTick || poison != std::max( 0, it->poison - 2 ) ||
                        it->hp - hp != PoisonDamage( it->poison ) || hp <= 5) ) return false;
                    it->hp = hp;
                    it->poison = poison;
                }
            }
            return present == members.size() && present != 0;
        }

        State Goal() const
        {
            if( duration ) return elapsed >= duration ? Complete : Running;
            bool injured = false;
            for( const auto& m : members )
            {
                auto* cr = m.actor;
                if( option == PlayerHealed && cr->GetId() != owner ) continue;
                if( m.hp >= cr->GetParam( ST_MAX_LIFE ) ) continue;
                if( cr->Data.Params[NoHeal] || cr->GetParam( ST_HEALING_RATE ) <= 0 ) return CannotHeal;
                injured = true;
            }
            return injured ? Running : Complete;
        }

        void Credit( uint seconds, bool heal )
        {
            for( auto& m : members )
            {
                m.credit += seconds;
                if( m.credit >= Period )
                {
                    m.credit -= Period;
                    auto* cr = m.actor;
                    if( heal && !cr->Data.Params[NoHeal] )
                    {
                        const int amount = std::min( cr->GetParam( ST_HEALING_RATE ), cr->GetParam( ST_MAX_LIFE ) - m.hp );
                        if( amount > 0 )
                        {
                            cr->ChangeParam( ST_CURRENT_HP );
                            cr->Data.Params[ST_CURRENT_HP] += amount;
                            m.hp += amount;
                            cr->Send_Param( ST_CURRENT_HP );
                        }
                    }
                }
                FOServer::SetAnyData( m.key, reinterpret_cast<const uint8*>( &m.credit ), sizeof(m.credit) );
            }
        }
    };

    inline Session session;
    inline Client* advancing = nullptr;

    inline bool ShouldStop( Critter* poisonTick = nullptr )
    {
        if( !advancing ) return false;
        auto* data = channel.load();
        return !data || data->RestState() != Running || data->pauseRequested || !session.Safe( advancing, false, poisonTick );
    }

    inline bool Tick()
    {
        auto* data = channel.load();
        if( !data ) return false;
        const auto status = data->RestState();
        if( status == Cancel ) data->RestStatus( Interrupted );
        if( status != Requested && status != Running ) return false;
        const bool start = status == Requested;
        const auto now = GetTickCount64();
        if( !start && now < session.next ) return true;
        Client* player = nullptr;
        {
            SCOPE_LOCK( FOServer::ConnectedClientsLocker );
            for( auto* cl : FOServer::ConnectedClients )
                if( cl->IsOnline() && cl->GameState == STATE_PLAYING ) { player = cl; break; }
        }
        if( Timer::IsGamePaused() || data->pauseRequested || !session.Safe( player, start ) )
        {
            data->RestStatus( start ? Unsafe : Interrupted );
            return false;
        }
        if( start )
        {
            const int option = data->restOption;
            if( option < 0 || option >= Count ) { data->RestStatus( Unsafe ); return false; }
            session.option = option;
            session.elapsed = 0;
            session.duration = Duration( option, GameOpt.Hour * 3600 + GameOpt.Minute * 60 + GameOpt.Second );
            if( InterlockedCompareExchange( &data->restState, Running, Requested ) != Requested ) return false;
        }
        auto result = session.Goal();
        if( result != Running ) { data->RestStatus( result ); return false; }
        uint step = 600;
        if( session.duration ) step = std::min( step, session.duration - session.elapsed );
        for( const auto& m : session.members ) step = std::min( step, Period - m.credit );
        const uint before = GameOpt.FullSecond;
        advancing = player;
        FOServer::AdvanceWorldTime( step );
        const uint delta = GameOpt.FullSecond - before;
        const bool stopped = ShouldStop() || delta != step;
        advancing = nullptr;
        session.elapsed += delta;
        if( delta <= step ) session.Credit( delta, !stopped );
        session.next = now + 100;
        InterlockedExchange( &data->restElapsed, session.elapsed );
        if( !player->IsNotValid && player->IsOnline() )
            player->Send_GameInfo( MapMngr.GetMap( player->GetMap(), false ) );
        result = stopped ? Interrupted : session.Goal();
        if( result != Running ) data->RestStatus( result );
        return true;
    }
}
