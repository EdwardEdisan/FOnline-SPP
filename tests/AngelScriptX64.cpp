#include <angelscript.h>
#include <cstdio>

static asQWORD Add(asQWORD a, asQWORD b)
{
    return a + b;
}

int main()
{
    static_assert(sizeof(void*) == 8);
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
