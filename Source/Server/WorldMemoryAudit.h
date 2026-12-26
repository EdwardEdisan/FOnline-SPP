#pragma once

#include <atomic>
#include <cstddef>
#include <new>

// Server-only scalar heap allocations. Stack objects and copies in STL
// containers are not world-owned allocations. No per-object ABI fields.
namespace WorldMemoryAudit
{
    inline bool enabled = false; // Set before starting the server threads.
    template<class T> inline std::atomic<size_t> allocated{ 0 };
    template<class T> inline std::atomic<size_t> released{ 0 };

    template<class T> void* Allocate( size_t size )
    {
        void* ptr = ::operator new( size );
        if( enabled )
            allocated<T>.fetch_add( 1, std::memory_order_relaxed );
        return ptr;
    }

    template<class T> void Free( void* ptr ) noexcept
    {
        if( enabled && ptr )
            released<T>.fetch_add( 1, std::memory_order_relaxed );
        ::operator delete( ptr );
    }
}
