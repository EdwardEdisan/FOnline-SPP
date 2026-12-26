# FOClassic

SPP builds the engine together with the PReloaded extensions for Windows x64. Use the repository root from an MSVC x64 developer prompt.

```powershell
cmake --preset windows-x64
cmake --build --preset release-x64 --target check-x64-tools
```

See [build and deployment](../BUILD-x64.md), [dependencies](../docs/DEPENDENCIES.md) and the [engine license](LICENSE.md).
