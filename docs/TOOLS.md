# Інструменти PReloaded

## Готові програми x64

У [PReloaded/Tools](../PReloaded/Tools) кожна з 18 програм має окрему папку, один EXE для AMD64 і власні ресурси. Для першого запуску з кореня репозиторію виконай

```bat
git lfs pull
Deploy-x64.bat
Deploy-Tools.bat
```

Якщо вже розгорнуто сервер у `runtime/x64`, достатньо `Deploy-Tools.bat`. Закрий редактори перед оновленням. Запускай EXE з відповідної папки в `runtime/x64/Tools`. Наприклад, `runtime/x64/Tools/WorldEditor/WorldEditor.exe`. Редактори працюють із даними в `runtime/x64/Server`. Перед редагуванням зроби резервну копію даних. Наявні конфігурації редакторів, графіка й скрипти під час повторного розгортання зберігаються.

## Збірка C# для x64

З кореня репозиторію запусти `Build-Tools.bat`. Потрібні Visual Studio або Build Tools із MSBuild, компілятор C# та .NET Framework 4.8 Targeting Pack. Команда копіює проєкти у `build/tools-x64/src`, збирає Release і перевіряє архітектуру восьми збірок у `build/tools-x64/bin`. Це окрема команда, незалежна від збірки C++.

| Проєкти | Початкові налаштування |
| --- | --- |
| CritableEditor, DATLib, FOCommon | .NET Framework 2.0, AnyCPU |
| FOMonitor | .NET Framework 3.5, AnyCPU |
| ScriptHost, WorldEditor | .NET Framework 4.0, AnyCPU |
| ObjectEditor | .NET Framework 4.0, x86 |
| TiledMapper | .NET Framework 2.0, вихідний код у `foclassic/Legacy/TiledMapper/src` |

Сім проєктів у PReloaded/Tools переведено на .NET Framework 4.8 та x64. У таблиці наведено попередні налаштування. Для TiledMapper із каталогу Legacy платформа і версія .NET задаються під час збірки. Конфігурація запуску з `cmake/Tools-x64.config` вибирає CLR 4, зокрема для CritableEditor. Для посилань на сторонні DLL використано наявні в репозиторії копії ObjectListView, Ionic.Zip, CSScriptLibrary і zlib.net. WorldEditor у початковій конфігурації пише результат до каталогу проєкту. Для ізоляції задано окремий OutDir.

## Результати перевірки на окремій копії даних

Запускай EXE з розгорнутих каталогів, де є конфігурації й ресурси. Папки DATLib, FOCommon і ScriptHost містять бібліотеки, які використовують редактори.

| Програма | Перевірено |
| --- | --- |
| ObjectEditor | Завантажено FOOBJ.MSG і 53 прототипи з armor.fopro |
| WorldEditor | Завантажено FOOBJ.MSG, ігрові дані, зони, карти й локації |
| CritableEditor | Прочитано 7 560 значень. Збереження без змін побайтно відтворило оригінал. Після зміни чотирьох значень таблицю повторно відкрито й звірено |
| TiledMapper | Запуск без конфіга з комплектними Server/maps/presets, збереження і повторне відкриття тестової карти 12 × 14 |
| FOMonitor | Знайдено Client/logs, розібрано тестовий запис гравця. Для F2 підтримується стандартне ім’я YYYY.MM.DD_HH-MM-SS.txt |

Збереження світу й прототипів, ScriptHost, експорт карти у формат гри та журнал F2 з живої сесії потребують окремого тесту.

## Оновлення програм

Після успішної збірки `Build-Tools.bat` виконай `cmake -DPUBLISH=ON -P cmake/ToolFolders.cmake`, щоб оновити готові файли в `PReloaded/Tools` і конфігуратор у `PReloaded/Client`. Перевірка без запису доступна через `cmake -P cmake/ToolFolders.cmake`. Команда `Deploy-Tools.bat` копіює виконувані файли, DLL і ресурси у відповідні папки в `runtime/x64/Tools`. Вона залишає локальні конфігурації та робочі дані редакторів.

## Програми x64

| Папка | Призначення |
| --- | --- |
| FOConfig | Налаштування сусіднього Client, включно з адресою та портом сервера |
| DialogEditor | Записи вузлів і реплік та тексти у файлах .fodlg |
| CritterTypesCFG_Editor | Параметри й анімації в Server/data/CritterTypes.cfg |
| FonlineReloaded_Critter_Editor | Параметри прототипів за PID у Server/proto/critters |
| fo2077_Map_Text_Massive_Critter_Editor | Параметри NPC на карті, фільтр і групова зміна однакових полів |
| FOMAP_5v4v_Converter | Перетворення текстових карт версії 5 у версію 4. Копії потрапляють у Converted. Невідомі параметри та наявні файли викликають повідомлення про помилку |
| CodeGenerator | Генерація коду Pascal за назвами з combat_perks.txt |
| Fonline_Color_Converter | Перерахунок між RGB, ARGB, десятковим і шістнадцятковим записом |
| MapperColorTool | Окремий інструмент кольорів Mapper |
| MacGyver | Оригінальна .NET-програма з MacGyver.cfg і ObjectListView.dll |
| CleaningTool | Пошук старіших за вихідні файли кешів .fosb, .fosp і .fomapb. Видалення після підтвердження |
| Character-Planner | Планувальник персонажа |
| FEV | Редактор і переглядач FRM. Вивід у Exports |

Чотири табличні редактори написано заново в `tools-src/Editor.cs`. Вони редагують наявні поля. Використовуй Open, Filter та Save as. Для масової зміни виділи рядки з однаковою назвою поля, активуй рядок зі зразком і натисни Apply to selection. Під час перезапису попередня версія зберігається поряд із розширенням .bak. Редактори не відтворюють графічне дерево діалогів, попередній перегляд анімацій або всі команди старих інтерфейсів. Для них у Git є версія Win32 в коміті a4be90b.

Тести `tests/ToolsX64.cs` перевіряють читання, побайтову тотожність без змін, запис і повторне читання копій даних чотирьох форматів. Також є перевірки конвертації, генерації та відбору застарілих кешів. Для MacGyver і MapperColorTool використано наявні IL-only збірки з a4be90b, повторно зібрані через ILDasm та ILAsm для AMD64. Вони постачаються готовими. Вихідні коди цих двох програм не входять до Build-Tools.bat.

## Java

Потрібен JDK 17+ x64. За потреби встанови JAVA_HOME на каталог JDK. Запускай EXE, який вибирає 64-бітну Java. Перевірено запуск обох вікон на Microsoft OpenJDK 21. Власні JAR у попередньому коміті були пошкоджені. Використані збірки автора Sasabmeg:

- [Character Planner](https://github.com/Sasabmeg/foclassic-char-planner/tree/72a4d8fd326e52a4c53ea7ec040872f89baed4d5), target/foclassic-char-planner.jar, SHA-256 `54742E52704EB0992D2B3373982A2C4EC119F39D2A1F00EA5CA10C46055624B7`.
- [FEV](https://github.com/Sasabmeg/FEV/tree/8e233a213fd1b22101b0ac80d998d02563751841), target/FEV.jar, SHA-256 оригіналу `611EC7B9B45EB3DF1224F9D55E65474046DC6D1F9DFADBE29F377F765C5F5027`. Для цієї версії `tools-src/ConfigureFEV.ps1 -Jar <копія оригіналу>` замінює два абсолютні шляхи розробника на поточну папку та Exports. Поставлений JAR уже адаптований.
