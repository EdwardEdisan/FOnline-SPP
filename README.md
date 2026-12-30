# FOnline-SPP

[Play the Windows x64 package](Game/README.md) or [build from source](BUILD-x64.md). See the [architecture](docs/ARCHITECTURE.md), [complete directory guide](docs/PROJECT-STRUCTURE.md), [test report](docs/REGRESSION.md) and [agent workflows](AGENTS.md).

FOnline-SPP is a single-player project for Windows x64. The OpenGL client connects to a local server by default. Development takes place on `main`, with [refactoring notes](docs/REFACTORING.md) and an [archived roadmap](ROADMAP.md).

The project builds on [FOnline-BraveNewWorld](https://github.com/Sasabmeg/FOnline-BraveNewWorld), FOClassic and PReloaded. See the [license](LICENSE) and the original project notes below for attribution.

## Windows x64 quick start

For the local world menu, build from source with `Build.bat Release`, run `Deploy.bat Release` and open `runtime\x64\FOnline.exe`. Choose **New Game** or **Load Game**, then select a world and click **Play**. **Continue** opens the most recent save. Press Esc at login or use Exit in the game menu to save and return to the world list. Back up the entire `Server/Worlds/<WorldId>` directory for a named world. See [local session instructions](BUILD-x64.md#play-from-the-local-world-menu). The original save paths below apply when no world ID is selected.

The local server owns your world and characters. To move your progress, stop the server and copy both `runtime/x64/Server/save/` and `runtime/x64/Server/save-backups/`. Keep the entire save directory, including `clients/`. Each application keeps its own settings, logs and cache.

Removed or renamed server files tracked by the deployment manifest and their compiled caches move to a local `.retired-<GUID>` directory next to the manifest. If the old file has local edits, deployment stops first. Save those edits outside the installation and merge them into the appropriate source file before retrying.

When updating an existing installation, Deploy preserves local server data edits and reports conflicts before copying. If files differ without a baseline or both sides changed, back up both versions, reconcile the listed files in `runtime/x64/Server` with the sources in `Content` (config, data, dialogs, maps, proto, text) or `Scripts`, then retry. Keep `runtime/x64/server-data.sha256.csv` with the installation.

The [Release binaries](Game/) include Server, ClientGL, MapperGL, ASCompiler and eight x64 script extensions. Install Git and Git LFS, then run these commands in Command Prompt. If you already have a clone, open its root directory and start with `git lfs pull`.

```bat
git clone https://github.com/EdwardEdisan/FOnline-SPP.git
cd FOnline-SPP
git lfs pull
Deploy.bat
Run-Server.bat
```

Wait for `Starting game loop` in `runtime/x64/Server/FOnlineServer.log`, then run `Run-Client.bat`. Use `Run-Mapper.bat` to edit maps offline. The server saves hourly by default and on normal shutdown. The [x64 guide](BUILD-x64.md) covers updates and [world recovery](BUILD-x64.md#world-saves-and-recovery).

Windows x64 with OpenGL is the supported engine configuration. Use `Build-Deploy.bat` to build and deploy locally, then `Check-Scripts.bat` to verify the deployed scripts. See [legacy Win32](BUILD-x86.md) and [editor builds](docs/TOOLS.md).

## Project history

The following notes and download links describe the original projects. Use the quick start above for FOnline-SPP.

<details>
<summary>Original FOClassic, PReloaded and Brave New World notes</summary>

| | FOClassic | PReloaded | Brave New World update |
|:----------:|:----------:|:-----------:|:------------------:|
| Description |Based on Fallout Online engine which became open source a few years ago. Most used revision was taken and improved by Rotators.  | A simplified version of Reloaded Season 3 as an example to use as test or integrate FOclassic into existing repos. | New features for the previous two, code fixes or improvements both to engine and scripts. |
| Aim | The purpose of this was to determined before FOnline becoming open source, probably to help existing servers with bug fixes, patches. | For testing and ease of access to a working FOclassic engine/server/client bundle. | Further updates and fixes in an independent way, the aim was to publish separate tags with easy diffs as usable parts. |
| License | GPL3 | IDK | If you use these patches together with the other two, then those licenses take priority (GPL3), otherwise do what you want with it. (MIT)|

## FOnline-BraveNewWorld
FOClassic and PReloaded project, mostly for fodev.net tutorials or module code shares.

Idea and goal of this project:
- A layer between development and server running, helping server owners to be able to set up and host their servers with minimal coding knowledge, as most important or mainstream changes or features would be available
- Allow easier development and get to know FOnline SDK, for this purpose some tutorials have also been posted on fodev.net (Slowhand)
- Allow sharing of code pieces, that any server can integrating with minimal effort and knowledge. Ofc code changes to AngelScript are prefered over code changes to Engine, because they are easier to integrate and less risky compatibility wise or even causing crashes. 
   - There were many servers with closed modifications, some did the very same thing, sometimes for competition, which is a waste of dev time. 
   - Allow for rogue developers, to share their work, without affiliating to any servers. 

So for these reasons, changes must be cleanly written and well documented, possibly both in code, discussions, wiki or issues. Every change should be commited to an issue and big updates if any, should be linked to more issues if it was not possible to segregate.

Since I only work from time to time on this project, not sure if anyone would suggest pull request, I could respond in an acceptable timeframe, so for now be free to fork it or contact me on discord ( https://discord.gg/fwwjvKbNEu ) for more info.


## Download

Well, in case you are new to git and have trouble getting all parts together, here are some snapshots:

2023-06-01 Spearfishing test: use latest below<br>
2024-03-25 Car Tracker and Hub Parkinglot<br>
2024-05-22 Tragic the Garnering Collectible<br>
2024-06-03 NPC names and quest colors, ~find command, Status and Misc text (XP, Shocked), plasma/fire/electric damage effects<br>
2026-03-25 LATEST THAT I BOTHERED TO UPLOAD: https://www.dropbox.com/scl/fi/z01w3y4sfph2inilvy050/FOClassic_BNW_2026_03_25.zip?rlkey=qt4zvh7wuvj6uwehc9tkzuwey&st=v48y8aoi&dl=0
<br>

Working versions or ones that need testing may be added later, periodaically, but should not count on them.<br>

Jinexd Jack interface: (download from Dropbox if there is fresh version, so my LFS quota doesn't drop) <br>
2024-05-30 Jinxed Jack interface, added pickup/container filter buttons: https://www.dropbox.com/scl/fi/y9khvvrfkskn1hu4ly868/JinxedJack.zip?rlkey=hzuq2ezgsl2utc63ue0bhnff2&st=wkoymh2q&dl=0

2025-05-15 Last update is Hex Trow Flares to detect sneaker.
https://www.dropbox.com/scl/fi/14p4sekr2759wknimslue/FOClassic-BNW_2025-05-15_FlareHexThrow.zip?rlkey=d1o4ckq07sn8fx1cecnvknwfa&st=36fwisuw&dl=0

</details>
