#pragma once

#include <mutex>
#include <new>
#include <cstdint>
#include <cstdlib>
#include "Log.h"
#ifdef FO_WINDOWS
# include <DbgHelp.h>
#endif

// Opt-in diagnostic allocator. Keep metadata with each block so recording a
// script allocation never requires another allocation in a tracking container.
namespace ScriptMemoryAudit
{
    struct alignas(16) Block
    {
        Block* prev;
        Block* next;
        size_t size;
#ifdef FO_WINDOWS
        void* frames[6];
        unsigned short count;
#endif
    };

    static std::mutex locker;
    static Block* head = nullptr;
    static uint64 allocations = 0, frees = 0, allocatedBytes = 0, freedBytes = 0;

    static void* Allocate( size_t size )
    {
        if( size > SIZE_MAX - sizeof(Block) )
            return nullptr;
        void* memory = malloc( sizeof(Block) + size );
        if( !memory )
            return nullptr;
        auto* block = new( memory ) Block{};
        block->size = size;
#ifdef FO_WINDOWS
        block->count = CaptureStackBackTrace( 1, 6, block->frames, nullptr );
#endif
        std::lock_guard<std::mutex> guard( locker );
        block->prev = nullptr;
        block->next = head;
        if( head )
            head->prev = block;
        head = block;
        ++allocations;
        allocatedBytes += size;
        return block + 1;
    }

    static void Free( void* ptr )
    {
        if( !ptr )
            return;
        auto* block = static_cast<Block*>( ptr ) - 1;
        {
            std::lock_guard<std::mutex> guard( locker );
            if( block->next )
                block->next->prev = block->prev;
            if( block->prev )
                block->prev->next = block->next;
            else
                head = block->next;
            ++frees;
            freedBytes += block->size;
        }
        free( block );
    }

    static void Report( const char* phase, bool details = false )
    {
        uint64 allocated, released, bytesIn, bytesOut;
#ifdef FO_WINDOWS
        Block samples[32];
        unsigned count = 0;
#endif
        {
            std::lock_guard<std::mutex> guard( locker );
            allocated = allocations;
            released = frees;
            bytesIn = allocatedBytes;
            bytesOut = freedBytes;
#ifdef FO_WINDOWS
            if( details )
                for( Block* block = head; block && count < 32; block = block->next )
                    samples[count++] = *block;
#endif
        }
        WriteLog( "ScriptMemory %s allocations=%llu frees=%llu allocatedBytes=%llu freedBytes=%llu\n",
                  phase, allocated, released, bytesIn, bytesOut );
#ifdef FO_WINDOWS
        if( !count )
            return;
        HANDLE process = GetCurrentProcess();
        const bool symbols = SymInitialize( process, ".", TRUE ) != FALSE;
        for( unsigned shown = 0; shown < count; ++shown )
        {
            const Block* block = &samples[shown];
            WriteLog( "ScriptMemory outstanding size=%zu\n", block->size );
            for( unsigned i = 0; i < block->count; ++i )
            {
                alignas(SYMBOL_INFO) char storage[sizeof(SYMBOL_INFO) + 512] = {};
                auto* symbol = reinterpret_cast<SYMBOL_INFO*>( storage );
                symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
                symbol->MaxNameLen = 512;
                DWORD64 offset = 0;
                if( symbols && SymFromAddr( process, reinterpret_cast<DWORD64>( block->frames[i] ), &offset, symbol ) )
                    WriteLog( "  %s+%llu\n", symbol->Name, offset );
                else
                    WriteLog( "  %p\n", block->frames[i] );
            }
        }
        if( symbols )
            SymCleanup( process );
#endif
    }
}
