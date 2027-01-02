# Gameplay controls

Open **Settings ? Controls** from the main menu. Select an action with the mouse or Up and Down. Click its row or press Enter, then press the new key. Use the wheel, Page Up, Page Down or the page buttons for longer lists.

- An unused key is assigned immediately. If it already belongs to another listed action, review the proposed swap and press Enter or click **Swap**. Esc cancels the proposal.
- A row keeps its modifier. To change Shift+F5 to Shift+J, select **Message panel** and press J. Plain J and plain F5 stay independent.
- Choose **Defaults** or press Delete and confirm to restore the installed layout. Esc cancels. Changes save immediately for this client across worlds, private play, hosting and joining.

## Default shortcut audit

| Input | Normal gameplay behavior |
| --- | --- |
| Space, Ctrl+Space | Private pause outside combat or end turn in turn-based combat, end combat request |
| F5, F9 | Private quicksave and confirmed quickload |
| Shift+F5, Shift+F9 | Message panel and player awareness in both modes |
| F1?F4 | Help, save log, screenshot, interface |
| F6?F8 | Player names, NPC awareness, mouse scrolling |
| F10?F12 | Territory zones, window mode and territory messages, minimize |
| I, C, P, U, Tab, Y, O | Inventory, character, Pip-Boy, Fix-Boy, minimap, skills, menu |
| A, B, N, G, W | Attack, change hands, attack mode, pickup, item highlighting or condition |
| Q, M, T, Z | Look and move cursors, groups, hold to zoom |
| Home, Scroll Lock, slash, comma, period, brackets | Center, follow, time, rotation, sight and weapon ranges |
| 1?8 | Sneak, lockpick, steal, traps, first aid, doctor, science, repair |
| Ctrl+F1 | Legacy cursor |
| Installed script bindings | [Client.cfg](../Config/Client/Client.cfg) supplies reload, stop, item groups, targeting, trackers and overlays |

## Ownership and limits

[Controls.h](../Source/Client/Controls.h) reads the installed `Client.cfg` Bindings section and combines supported single-key or single-modifier shortcuts with the native list. The profile stores key permutations, so actions sharing the same original shortcut move together. Changing `Client.cfg` later changes the underlying action. Developer commands, custom GM macros, mouse buttons, navigation, multi-modifier combinations and text entry have no dedicated rows. Conflict checks cover the listed gameplay shortcuts.

[WorldMenu.cpp](../Source/Client/WorldMenu.cpp) edits `Client/Controls.cfg`. The SPP1 file contains layer, physical scan code and original scan code for each changed entry. Invalid permutations fall back to defaults. A failed write leaves the active layout unchanged. World saves do not contain this file.

[ClientKeyboard.cpp](../Source/Client/ClientKeyboard.cpp) applies the profile after the existing Engine.cfg KeyboardRemap and before [script dispatch](../Scripts/Client/client_io.fos) and native actions. Key releases follow the key selected on press. The client leaves login, dialogue and native text entry on their existing input path. Settings do not grant private actions to multiplayer clients.

See [regression checks](REGRESSION.md#gameplay-controls).
