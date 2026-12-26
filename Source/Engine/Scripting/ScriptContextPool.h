#pragma once

#include <angelscript.h>
#include <array>
#include <memory>
#include <utility>

namespace Script
{
    // Only contexts created by the runtime own a diagnostic string in slot 0.
    struct ReleaseContext
    {
        void operator()( asIScriptContext* ctx ) const noexcept
        {
            delete[] static_cast<char*>( ctx->SetUserData( nullptr ) );
            ctx->Release();
        }
    };
    using ContextOwner = std::unique_ptr<asIScriptContext, ReleaseContext>;
    using ContextPool = std::array<ContextOwner, 10>;

    template<typename Factory>
    bool InitContextPool( ContextPool& pool, Factory create )
    {
        ContextPool pending;
        for( auto& context : pending )
        {
            context = create();
            if( !context )
                return false;
        }
        pool = std::move( pending );
        return true;
    }
}
