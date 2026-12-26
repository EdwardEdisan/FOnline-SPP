---
name: mapper-development
description: Розробка MapperGL у SPP, його AngelScript-плагінів, команд, вибору об’єктів, читання й запису формату карт. Для зміни конкретної карти використовуй game-content. TiledMapper та WorldEditor належать tools-development.
---

# MapperGL

## Розділити шари

Читання й запис карт перевір у [ProtoMap.cpp](../../../Source/Engine/World/ProtoMap.cpp). Після зміни формату перевір завантаження збереженої копії сервером без кешу .fomapb.

Для відображення карти, персонажів і предметів перевір [HexManager, CritterCl та ItemHex](../../../Source/Engine/World/). Ці модулі також використовує ClientGL.

Спільну обробку клавіш дивись у [Source/Engine/Input](../../../Source/Engine/Input/). Після її зміни перевір обидві програми через `Check-x64.bat Release`. Тест `--CheckGraphicsResources` охоплює зіставлення клавіш, скидання стану й редагування UTF-8.

Власні скрипти редагуй у [Scripts/Mapper](../../../Scripts/Mapper/). Спільні модулі лежать у Scripts/Shared, реєстрації в Scripts/scripts.cfg. Чотири дерева об’єднує cmake/ScriptSources.ps1. Перевіряй включення також у MapperUtils.cpp, який читає _mapper_defines.fos під час збірки C++.

Для команди або плагіна перевір секції Mapper scripts та Mapper binds у [scripts.cfg](../../../Scripts/scripts.cfg), модулі mapper_main і mapper_plugin. Для вбудованої операції простеж [MapperScriptMaps.cpp](../../../Source/Mapper/MapperScriptMaps.cpp), зокрема Global_SaveMap для запису. Якщо потрібні зміни спільного API або DLL MapperUtils, застосуй [engine-development](../engine-development/SKILL.md).

[Mapper.cfg](../../../PReloaded/Mapper/Mapper.cfg) визначає ClientPath і ServerPath. Mapper перемикає корінь FileManager між двома наборами даних. Простеж активний корінь до й після операції, включно з помилкою. Перевір шлях серверних скриптів та бібліотек окремо від клієнтського art.

## Перевірити на копії

1. З кореня запусти `.\Build.bat Release mapper`. У build/x64/mapper-test звір сусідні Mapper, Server і Client та SHA-256 потрібної карти. [Правила оновлення](../../../docs/DEPENDENCY-MAP.md) можуть зберегти локальні зміни.
2. З каталогу Mapper запусти `.\MapperGL.exe --GraphicsSmoke 30 --FileLog --Map landersp_Gate`. Перевір завантаження потрібної карти й кадри в Mapper.log. Для іншого сценарію підстав карту з відповідними об’єктами.
3. Для зміни запису збережи окрему копію без редагування. Порівняй байти або поясни допустиму нормалізацію. Зміни один об’єкт, запиши, закрий і відкрий знову. Звір координати, напрямок, PID, скрипти та незачеплені поля. Для зміни формату перевір читання сервером.
4. Для регресії на межі редакторів і гри застосуй [TestContent.ps1](../../../tests/TestContent.ps1) після збірки Release та інструментів. Він відкриває карту в Mapper. Запис через власний інтерфейс Mapper перевіряй окремо.

Відрізняй джерело в Content/maps, робочу копію Server/maps і кеш .fomapb. Зафіксуй фактичний шлях файлу, який зберіг і перечитав редактор.
