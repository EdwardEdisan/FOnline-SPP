# FOnline SPP for Windows x64

## Play locally

1. Keep this directory together. Copy it to a writable location before playing or editing. When using a Git checkout, run `git lfs pull` at the repository root first.
2. Open `Server/Server.exe` and click **Start**. Wait for `Starting game loop` in `Server/FOnlineServer.log`.
3. Open `Client/ClientGL.exe`. Connect to `localhost` on port `2241` with the supplied settings. The server must remain running while you play.

Close the client before using `Client/FOConfig.exe`. Select **Use local server** to read the port from the neighboring server configuration and save your changes. Use `Mapper/MapperGL.exe` for offline map work. The rest of the tools live in `Tools/Administration`, `Tools/Converters` and `Tools/Utilities`. Managed tools require .NET Framework 4.8. Character Planner and FEV also need Java. The programs under `Tools/Editors` can modify the server's data. Work on a copy.

## Keep your progress

Stop the server normally and wait for it to finish saving before copying or replacing files. Keep `Server/save` and `Server/save-backups` together. They contain your world, characters and recovery data. A fresh package has neither folder.

To restore a backup, stop the server, make a separate copy of both folders and open PowerShell in this directory. Run `.\Server\Restore-World.ps1 -Generation current`. Use `previous` for the older generation. Check the loaded world in the server log and verify your character after restarting.

If graphics are missing, check `Client/fallout.dat` and `Client/data/base.zip`. Small text files beginning with a Git LFS pointer are placeholders. Restore the assets from the original checkout and copy the complete installation again.
