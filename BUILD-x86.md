# Archived Win32 build

The root project targets Windows x64. Use [the x64 guide](BUILD-x64.md) for the current build. Revision `f0d1381` retains the former Win32 environment and DirectX 9 path for historical reference. Inspect it in a separate checkout.

The old installation stored worlds in `runtime/Server/save`. The current one uses `runtime/x64/Server/save`. There is no automatic conversion or compatibility guarantee. Preserve the complete original installation when studying an old save. Never mix 32-bit extensions with the current server or compiler.
