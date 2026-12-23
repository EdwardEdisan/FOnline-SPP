# Інструменти PReloaded

## Готові програми x64

У [PReloaded/Tools/x64](../PReloaded/Tools/x64) є п’ять програм Release, сім DLL і конфігурації для .NET Framework 4.8. Для першого запуску з кореня репозиторію виконай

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

Запускай EXE з розгорнутих каталогів, де є конфігурації й ресурси. Папка x64 призначена для постачання файлів.

| Програма | Перевірено |
| --- | --- |
| ObjectEditor | Завантажено FOOBJ.MSG і 53 прототипи з armor.fopro |
| WorldEditor | Завантажено FOOBJ.MSG, ігрові дані, зони, карти й локації |
| CritableEditor | Прочитано 7 560 значень. Збереження без змін побайтно відтворило оригінал. Після зміни чотирьох значень таблицю повторно відкрито й звірено |
| TiledMapper | Запуск без конфіга з комплектними Server/maps/presets, збереження і повторне відкриття тестової карти 12 × 14 |
| FOMonitor | Знайдено Client/logs, розібрано тестовий запис гравця. Для F2 підтримується стандартне ім’я YYYY.MM.DD_HH-MM-SS.txt |

Збереження світу й прототипів, ScriptHost, експорт карти у формат гри та журнал F2 з живої сесії потребують окремого тесту.

## Старі Windows-програми

Перевірено відкриття вікон DialogEditor, MacGyver, CritterTypesCFG_Editor, CritterProtoEditor, code_generator, FO2077_map_text_massive_critter_editor, fomap_5v4v_converter, MapperColorTool і fonline_color_converter. Редагування й конвертацію файлів не перевірено. Для редакторів персонажів потрібні супровідні ресурси, зокрема critter_editor.dat. Запускай CritterProtoEditor з його власної папки, щоб шлях до сервера визначився правильно.

## Java

OpenJDK 21 повідомляє про пошкоджений центральний каталог ZIP у Character-Planner, усіх шести JAR версіях FEV і готовому CleaningTool. Правило в PReloaded/.gitattributes вимикає нормалізацію кінців рядків для JAR. Наявні файли потребують заміни або повторної збірки. Клас Cleaner, скомпільований окремо з вихідного коду, видалив два застарілі тестові кеші й зберіг новіший.

## Решта каталогів

- CleaningTool містить код Java. Character-Planner і FEV постачаються як JAR.
- CritterTypesCFG_Editor, FOMAP_5v4v_Converter, FonlineReloaded_Critter_Editor і fo2077_Map_Text_Massive_Critter_Editor містять проєкти Delphi. Для них потрібна окрема перевірка компілятора й компонентів.
- У DialogEditor, Fonline_Color_Converter і MacGyver немає локальних проєктів збірки. Для MacGyver є посилання в `PReloaded/Tools/MacGyver/SOURCE.md`.

Старі двійкові файли bin та obj вилучено з Git. Проміжні файли ігноруються.
