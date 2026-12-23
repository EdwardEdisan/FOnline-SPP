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

Початкові проєкти зберігають свої налаштування. Збірка перевизначає цільову платформу і версію .NET у MSBuild. Конфігурація запуску з `cmake/Tools-x64.config` вибирає CLR 4, зокрема для CritableEditor. Для посилань на сторонні DLL використано наявні в репозиторії копії ObjectListView, Ionic.Zip, CSScriptLibrary і zlib.net. WorldEditor у початковій конфігурації пише результат до каталогу проєкту. Для ізоляції задано окремий OutDir.

## Межі перевірки

Перевірено чисту збірку, архітектуру, розгортання та наявність залежностей. Графічний інтерфейс і сумісність даних потребують окремих перевірок. Початкові EXE в PReloaded/Tools залишено на місці.

1. Для ObjectEditor і WorldEditor перевірити завантаження конфігурацій, роботу ScriptHost та збереження копій прототипів і світу. Перевірити сигнатури WinAPI з параметрами розміру вказівника в ObjectEditor і FOMonitor.
2. Для TiledMapper перевірити сумісність із поточним FOCommon на копії карти. Для CritableEditor перевірити імпорт і експорт даних персонажів.
3. Для FOMonitor перевірити роботу з тестовим сервером на окремому порту.

## Решта каталогів

- CleaningTool містить код Java. Character-Planner і FEV постачаються як JAR.
- CritterTypesCFG_Editor, FOMAP_5v4v_Converter, FonlineReloaded_Critter_Editor і fo2077_Map_Text_Massive_Critter_Editor містять проєкти Delphi. Для них потрібна окрема перевірка компілятора й компонентів.
- У DialogEditor, Fonline_Color_Converter і MacGyver немає локальних проєктів збірки. Для MacGyver є посилання в `PReloaded/Tools/MacGyver/SOURCE.md`.

Архівні файли bin та obj, які вже відстежує Git, залишено на місці. Нові проміжні файли у цих каталогах ігноруються.
