# Інструменти й робочі дані

На базі `f32ffaf` у `cmake/ToolFolders.cmake:41–58` є 18 викликів tool. Для кожної папки перевіряється наявність рівно одного EXE. Це перевірка пакування. Нижче розрізнено шляхи, підтверджені кодом, налаштування та компоненти, для яких встановлено лише склад пакета.

## Готовий пакет Game

У [Game](../Game/README.md) FOConfig встановлено лише в Client. В Administration розміщено FOMonitor та консольний FOCmd. В Editors — вісім редакторів, у Converters — три конвертери й інструменти кольору, в Utilities — п’ять утиліт. Повну відповідність назв папок і джерел визначає [PublishGame.ps1](../cmake/PublishGame.ps1). Збережено імена EXE, за якими спільний код вибирає режим роботи. Окреме локальне розгортання Deploy-Tools.bat використовує попередню структуру runtime/x64/Tools без категорій.

### Підготовка нового пакета

З кореня репозиторію з Git LFS, Visual Studio та .NET Framework 4.8 targeting pack виконайте у PowerShell кожну команду після успішного завершення попередньої.

```powershell
.\Build.bat Release
.\Check-x64.bat Release
.\Build-Tools.bat
powershell.exe -NoProfile -ExecutionPolicy Bypass -File cmake/PublishGame.ps1 -Destination build/Game-candidate
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tests/TestToolWindows.ps1 -Stage build/Game-candidate
```

Програми під час запуску змінюють файли. Перевіряйте вікна на окремій копії кандидата, а для публікації сформуйте чистий пакет в іншій новій папці. Звірте зміни з Game перед оновленням. Скрипт відмовляється перезаписувати наявну інсталяцію. Пакет містить локальні бінарники Release, готові MacGyver і MapperColorTool та обидва JAR із PReloaded. Тест вікон охоплює FOConfig і 17 інших програм. FOCmd перевіряє tests/TestFOCmd.ps1.

## Джерела 18 програм

Код програм і бібліотек зберігається у [Tools](../Tools/). У PReloaded/Tools залишаються готові пакети, конфігурації, ресурси й сценарії, що виконуються під час роботи редакторів. [ToolPaths.props](../Tools/ToolPaths.props) визначає корінь пакетів для MSBuild. ObjectListView та Ionic.Zip беруться з пакета ObjectEditor. Для zlib.net та CSScriptLibrary використовуються окремі копії з ліцензіями в Tools/ThirdParty.

[GamePaths.cs](../Tools/Shared/GamePaths.cs) задає початкові папки табличних редакторів і FOConfig. Для портретів пріоритет має дерево відкритого документа з data/CritterTypes.cfg. Після перенесення Build-Tools.bat перевірив 828 діалогів (12 із попередженнями), зміни 28 полів у 14 NPC та попередній перегляд 846 із 861 прототипу.

Папки пакета та перелік залежностей задає [ToolFolders.cmake](../cmake/ToolFolders.cmake). Рядки нижче групують програми за способом збірки.

| Програми | Джерело та залежності |
| --- | --- |
| CritableEditor | [Tools/CritableEditor](../Tools/CritableEditor/), MSBuild, .NET Framework 4.8. Готовий EXE, конфігурація та HTML залишилися у PReloaded/Tools/CritableEditor |
| FOMonitor, ObjectEditor, WorldEditor | Проєкти Tools/FOMonitor, Tools/ObjectEditor і Tools/WorldEditor. ObjectListView, для редакторів також FOCommon, ScriptHost, CSScriptLibrary. ObjectEditor додатково DATLib, Ionic.Zip, zlib.net |
| TiledMapper | Tools/TiledMapper, FOCommon |
| FOConfig | [Tools/FOConfig/FOConfig.cs](../Tools/FOConfig/FOConfig.cs), Build-Config.bat, іконка з foclassic/Legacy |
| DialogEditor | [Граф діалогу](../Tools/DialogEditor/DialogGraph.cs) і [форма редактора](../Tools/DialogEditor/DialogView.cs). Tools/Build.bat компілює обидва файли разом із Tools/Shared/Editor.cs і Utilities.cs для DialogEditor.exe та ToolsTest.exe |
| CritterProtoEditor, CritterTypesCFG_Editor, масовий редактор NPC | Tools/CritterProtoEditor, Tools/NPCEditor, спільні Tools/Shared/Editor.cs і Utilities.cs. Для прототипів та типів додатково CritterPreview.cs, архів портретів і палітра рушія |
| CodeGenerator, конвертери FOMAP та кольорів, CleaningTool | Tools/Shared/Editor.cs і Utilities.cs, збірка через csc |
| Character-Planner, FEV | Tools/Shared/JavaTool.cs і окремі JAR з пакета |
| MacGyver, MapperColorTool | Готові EXE поза PUBLISH, MacGyver також потребує ObjectListView. Відтворення з джерел не підтверджене |

## CritableEditor і таблиця критичних ударів

Нижче описана поведінка до рефакторингу. Поточний Deploy [захищає локальні правки](REFACTORING.md). Зворотне копіювання до джерел залишається окремою дією.

1. `Deploy.bat` через `StageGame.ps1` і `DeployServerData.ps1` розгортає `Scripts/Server/Combat/critical_table.fos` у `runtime/x64/Server/scripts/`. `Deploy-Tools.bat:6` вимагає наявності цієї копії перед розгортанням **усіх** інструментів.
2. `Deploy-Tools.bat:14,23–24` переносить INI та HTML з пропуском наявних змінених файлів. Зміна шаблону може не дійти до встановленого редактора.
3. У [Data.cs](../Tools/CritableEditor/Data.cs#L116) редактор відкриває INI відносно робочої папки. У поточній збірці Program.Main встановлює її поруч з EXE до створення форми. Перші два рядки задають вхід і вихід, третій — FOCOMBAT.MSG. У шаблоні й локальному INI обидва шляхи таблиці ведуть до тієї самої копії в Server/scripts за запуску з Tools/CritableEditor.
4. `Data.cs:19,27,79` читає й записує байти через кодову сторінку 28591. `Scripts/Server/Combat/combat.fos:21,1905,1949,1990–2002` включає таблицю та використовує її для множника шкоди, ефектів, перевірок і повідомлень. Після правки потрібна перекомпіляція відповідного скрипта.
5. У перевірених сценаріях розгортання немає зворотного копіювання до джерела. Повторний Deploy може замінити правку. Під час аудиту обидві копії мали SHA-256 `63BB9A4F3A467DC7ECF97E37D15B99ED5D07A095E2886F20EF925D4CCD2507D1`. Втрату змін на робочій інсталяції не відтворювали.

### Перевірка перед зміною шляхів

У тимчасовій копії зі структурою Tools/CritableEditor і Server/{scripts,text} зберегти вихідний файл окремо. Відкрити з папки редактора, зберегти без правок і порівняти байти. Змінити один допустимий множник, повторно відкрити й перевірити решту таблиці. Зберегти змінений файл окремо до імітації повторного копіювання за правилами Deploy. Порівняти три копії. Потім перенести перевірену зміну в тестове джерело, підготувати чистий сервер, перекомпілювати та звірити відповідний критичний удар. Попередній приклад перевірки 7 560 значень є у [TOOLS.md](TOOLS.md).

## Запуск з іншої папки

CritableEditor, TiledMapper, FOMonitor та WorldEditor задають робочу папку поруч із EXE до створення форм. TiledMapper спершу перетворює аргумент карти на абсолютний шлях. ObjectEditor вибирає папку під час ініціалізації форми. Перевірено запуск цих п’яти програм із порожньої робочої папки без запису файлів до неї. Для пакетних EXE і двох JAR перевірено запуск у власних папках.

## Інші споживачі

| Компонент | Доказ і межа перевірки |
| --- | --- |
| DialogEditor, CritterTypesCFG_Editor, CritterProtoEditor, масовий редактор NPC | `Tools/Shared/Editor.cs:255–264` визначає початкову папку від EXE через два рівні вгору до Server і далі dialogs, data, proto/critters або maps. Користувач може вибрати інший файл. Перевірити фактичний шлях збереження за рядками 181–188 і 276 |
| Перегляд NPC | `Tools/Shared/CritterPreview.cs:233–237` пов’язує Server і Client/data. Після перенесення звіряти також портрет |
| ObjectEditor | `PReloaded/Tools/ObjectEditor/ObjectEditor.cfg:2–6` містить шляхи до data, FOOBJ.MSG, _defines.fos і FOClassic.fos. Scripts має іншу базу відліку. Перевірити фактичне вирішення шляху у процесі |
| WorldEditor | `PReloaded/Tools/WorldEditor/WorldEditor.cfg:2–28` посилається на тексти, діалоги, прототипи, карти, extensions, worldmap.fowm та worldmap.focwm. Deploy не копіює весь каталог extensions. З’ясувати, які налаштування активні |
| MacGyver, CodeGenerator | `Deploy-Tools.bat:12–13` постачає MacGyver.cfg і combat_perks.txt. Перший рядок MacGyver.cfg задає відносний шлях до Server |
| FOConfig | GamePaths.ClientConfig шукає FOnline.cfg поруч із EXE, потім у ../../Client відносно EXE. Reloaded.cfg читається з обраної папки. Перевірено запуск з Client та Tools/FOConfig зі сторонньої робочої папки |
| Character-Planner, FEV | У пакеті є JAR поряд із запускним EXE. Перевірити запуск з перенесеної папки |
| FOMonitor, TiledMapper, конвертери FOMAP та кольорів, MapperColorTool, CleaningTool | Підтверджено пакування. Шляхи читання й запису ще не перевірені. CleaningTool перевіряти лише на одноразових даних |

Для Mapper див. [залежності від двох коренів даних](DEPENDENCY-MAP.md). Для кожного редактора перед перенесенням фіксувати робочу папку, обраний файл, результат після повторного відкриття та споживача в грі.
