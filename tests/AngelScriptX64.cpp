#include <angelscript.h>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <cstring>
#include <vector>
#include "ScriptABI64.h"
#include "../Source/Engine/Scripting/ScriptContextPool.h"

extern "C" asQWORD CallX64(const asQWORD*, const asQWORD*, int, asQWORD);
extern "C" asQWORD GetReturnedDouble();

static double MixedArgs(asQWORD id, float a, const int* p, double b, asQWORD tail)
{
    return id == 0x100000007ULL && tail == 0x200000003ULL ? a + *p + b : 0.0;
}

static bool CheckNativeSlots()
{
    // Same register slots as Script::RunPrepared, plus one stack argument.
    const int value = 5;
    const float a = 1.25f;
    const double b = 2.5;
    asQWORD slots[5] = { 0x100000007ULL, 0, reinterpret_cast<asPWORD>(&value), 0, 0x200000003ULL };
    std::memcpy(&slots[1], &a, sizeof(a));
    std::memcpy(&slots[3], &b, sizeof(b));
    CallX64(slots, slots, static_cast<int>(sizeof(slots)), reinterpret_cast<asPWORD>(&MixedArgs));
    const asQWORD bits = GetReturnedDouble();
    double result;
    std::memcpy(&result, &bits, sizeof(result));
    return result == 8.75;
}

static asQWORD Add(asQWORD a, asQWORD b)
{
    return a + b;
}

// This probe runs on a single thread before the main test engine is created.
static size_t outstanding;
static void* CountAlloc(size_t size)
{
    void* p = std::malloc(size);
    if (p)
        ++outstanding;
    return p;
}

static void CountFree(void* p)
{
    if (p)
        --outstanding;
    std::free(p);
}

class Bytecode final : public asIBinaryStream
{
    std::vector<asBYTE> bytes;
    size_t pos = 0;
public:
    int Write(const void* data, asUINT size) override
    {
        auto* start = static_cast<const asBYTE*>(data);
        if (size)
            bytes.insert(bytes.end(), start, start + size);
        return 0;
    }
    int Read(void* data, asUINT size) override
    {
        if (size > bytes.size() - pos)
            return -1;
        if (size)
            std::memcpy(data, bytes.data() + pos, size);
        pos += size;
        return 0;
    }
};

static bool CheckSharedEnumCache()
{
    Bytecode cache[2];
    for (bool restore : {false, true})
    {
        auto* engine = asCreateScriptEngine(ANGELSCRIPT_VERSION);
        if (!engine)
            return false;
        bool ok = true;
        for (int i = 0; ok && i < 2; ++i)
        {
            auto* module = engine->GetModule(i ? "second" : "first", asGM_ALWAYS_CREATE);
            ok = module && (restore ? module->LoadByteCode(&cache[i]) >= 0 :
                module->AddScriptSection("probe", "shared enum SkinInfo { Unknown, No = -1 }") >= 0 &&
                module->Build() >= 0 && module->SaveByteCode(&cache[i]) >= 0);
            auto* type = ok ? module->GetTypeInfoByName("SkinInfo") : nullptr;
            asINT64 value = 0;
            ok = type && type->GetEnumValueByIndex(1, &value) && value == 0xFFFFFFFFLL;
        }
        engine->ShutDownAndRelease();
        if (!ok)
            return false;
    }
    return true;
}

static bool CheckSharedDefaults()
{
    if (asSetGlobalMemoryFunctions(CountAlloc, CountFree) < 0)
        return false;
    auto* engine = asCreateScriptEngine(ANGELSCRIPT_VERSION);
    bool ok = engine != nullptr;
    const char* source = "shared int value(int n = 42) { return n; } int run() { return value(); }";
    for (const char* name : { "first", "second" })
    {
        if (!ok)
            break;
        auto* module = engine->GetModule(name, asGM_ALWAYS_CREATE);
        ok = module && module->AddScriptSection(name, source) >= 0 && module->Build() >= 0;
        auto* ctx = ok ? engine->CreateContext() : nullptr;
        ok = ctx && ctx->Prepare(module->GetFunctionByDecl("int run()")) >= 0 &&
             ctx->Execute() == asEXECUTION_FINISHED && ctx->GetReturnDWord() == 42;
        if (ctx)
            ctx->Release();
    }
    if (engine)
        engine->Release();
    asResetGlobalMemoryFunctions();
    std::printf("AngelScript shared defaults: compiled and executed=%d, outstanding blocks=%zu\n", ok, outstanding);
    return ok && outstanding == 0;
}

static bool CheckContextPool()
{
    constexpr asPWORD counterKey = 1001;
    unsigned destroyed = 0;
    auto shutdown = [](asIScriptEngine* engine) { engine->ShutDownAndRelease(); };
    std::unique_ptr<asIScriptEngine, decltype(shutdown)> engine(asCreateScriptEngine(ANGELSCRIPT_VERSION));
    if (!engine)
        return false;
    engine->SetContextUserDataCleanupCallback([](asIScriptContext* ctx) {
        ++*static_cast<unsigned*>(ctx->GetUserData(counterKey));
    }, counterKey);
    auto create = [&]() {
        Script::ContextOwner ctx(engine->CreateContext());
        if (ctx)
        {
            ctx->SetUserData(new char[512]{});
            ctx->SetUserData(&destroyed, counterKey);
        }
        return ctx;
    };
    Script::ContextPool pool;
    if (!Script::InitContextPool(pool, create))
        return false;
    auto* original = pool.front().get();
    for (unsigned fail = 0; fail < pool.size(); ++fail)
    {
        const unsigned before = destroyed;
        unsigned index = 0;
        if (Script::InitContextPool(pool, [&]() {
                return index++ == fail ? Script::ContextOwner{} : create();
            }) || destroyed != before + fail || pool.front().get() != original)
            return false;
    }
    auto* module = engine->GetModule("pool", asGM_ALWAYS_CREATE);
    if (!module || module->AddScriptSection("pool", "int run(int n) { return 42 / n; }") < 0 ||
        module->Build() < 0)
        return false;
    auto* fn = module->GetFunctionByDecl("int run(int)");
    if (!fn || original->Prepare(fn) < 0 || original->SetArgDWord(0, 0) < 0 ||
        original->Execute() != asEXECUTION_EXCEPTION)
        return false;
    original->Abort();
    if (original->Unprepare() < 0 || original->Prepare(fn) < 0 || original->SetArgDWord(0, 2) < 0 ||
        original->Execute() != asEXECUTION_FINISHED || original->GetReturnDWord() != 21)
        return false;
    const unsigned before = destroyed;
    pool = {};
    pool = {};
    return destroyed == before + pool.size();
}

int main()
{
    static_assert(sizeof(void*) == 8);
    if (!CheckContextPool())
    {
        std::puts("AngelScript context pool rollback or reuse failed");
        return 6;
    }
    std::puts("AngelScript context pool rollback and exception recovery passed");
    if (!CheckSharedDefaults())
        return 4;
    if (!CheckSharedEnumCache())
    {
        std::puts("Shared enum bytecode round trip failed");
        return 5;
    }
    if (!CheckNativeSlots())
    {
        std::puts("Win64 mixed native arguments failed");
        return 3;
    }
    auto* engine = asCreateScriptEngine(ANGELSCRIPT_VERSION);
    if (!engine)
        return 1;

    bool ok = false;
    auto* module = engine->GetModule("probe", asGM_ALWAYS_CREATE);
    if (module && engine->RegisterGlobalFunction("uint64 add64(uint64, uint64)", asFUNCTION(Add), asCALL_CDECL) >= 0 &&
        module->AddScriptSection("test", "uint64 run() { return add64(uint64(1) << 32, 7); }") >= 0 &&
        module->Build() >= 0)
    {
        auto* ctx = engine->CreateContext();
        if (ctx)
        {
            auto* fn = module->GetFunctionByDecl("uint64 run()");
            ok = fn && ctx->Prepare(fn) >= 0 && ctx->Execute() == asEXECUTION_FINISHED &&
                 ctx->GetReturnQWord() == 0x100000007ULL;
            ctx->Release();
        }
    }
    engine->Release();
    std::puts(ok ? "AngelScript x64 native call passed" : "AngelScript x64 native call failed");
    return ok ? 0 : 2;
}
