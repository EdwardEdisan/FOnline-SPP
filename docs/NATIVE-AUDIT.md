# Native build inventory

[The CSV](native-inventory.csv) enumerates tracked native inputs, including templates, headers, library code and test fixtures. The post-move baseline is 461 paths. It describes one Windows Release configuration. An empty consumer column is insufficient evidence for deletion.

## Reproduce

Build all native targets including tests and FOCmd. Run the following in PowerShell and review the comparison before replacing the CSV.

~~~powershell
.\Build.bat Release
.\Check-x64.bat Release
$rows = .\tests\GetNativeInventory.ps1
Compare-Object (Import-Csv docs/native-inventory.csv) $rows -Property Source,CompiledBy,IncludedBy
$rows | Export-Csv build/native-inventory.csv -Encoding UTF8 -NoTypeInformation
~~~

`CompiledBy` records direct translation units in build.ninja. `IncludedBy` comes from the Ninja dependency database and includes transitive consumers. The pipe separates targets. The index cannot infer all linker inputs, script calls or runtime lookups. Investigate missing dependency records before interpreting an empty result.

## Build ownership

The [root project](../CMakeLists.txt) sets MSVC x64, runtime selection, test definitions and dependencies. [Engine setup](../cmake/Engine/CMakeLists.txt) initializes version information, generated headers, network constants and SDK inputs. [Role targets](../Source/Engine/cmake/) specify source lists, platform flags and libraries. [Shared](../Source/Engine/Shared/CMakeLists.txt) builds a library. Other files compile under distinct client, server, mapper or compiler definitions. Compare defines, include paths and symbol ownership before combining object code.

The original 66 root implementation files were reduced by removing an empty font file and the embedded single-player module. Of the remaining 64, 17 went to Server, eight to Client, two to Mapper and one to ASCompiler. The other 36 went to World, Graphics, Scripting, Core, Network, Input and Resources.

## ABI and lifecycle

- [Extension targets](../Source/Extensions/CMakeLists.txt) use generated SDK headers. The DLL set consists of Utils, client_utils, parameters, client_parameters, check_look, online_stats, MapperUtils and IntellisenseCreator with a 64 suffix. The script-facing names omit the suffix. The server role uses Utils, parameters, check_look, online_stats and IntellisenseCreator. The client uses client_utils and client_parameters. The mapper uses MapperUtils.
- Verify data layout with the Client, Server, Mapper, Item, Field, Script and WorldLayout ABI fixtures under tests. Rebuild native plugins with the same architecture and runtime. Inspect exception and shutdown paths when a callback owns a native object.
- FOCmd uses Shared and the same sanitizer settings. Its [tests](../tests/TestFOCmd.ps1) exercise the command-line reader in a temporary folder. Use a copy when inspecting a V1 world. Check truncated input, layout and record counts before trusting tool output.
- [CheckTargets.cmake](../cmake/CheckTargets.cmake) ties together graphics, buffer, file, media, script and server checks. [AddressSanitizer.cmake](../cmake/AddressSanitizer.cmake) lists instrumented targets. Keep annotations compatible across link boundaries.

## Known data detail

[CritterTypes.cfg](../Content/data/CritterTypes.cfg) includes duplicate ID 0 entries for hmjmps. File and message readers can therefore report different counts. Preserve the distinction when comparing a raw record count with unique runtime types. See [test results](REGRESSION.md) and [the historical record](REFACTORING.md).
