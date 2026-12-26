# Як файли потрапляють у гру

## Джерела після перенесення

| Джерело | Копія в інсталяції | Споживачі |
| --- | --- | --- |
| Content/dialogs | Server/dialogs | DialogEditor, WorldEditor, сервер |
| Content/maps | Server/maps | Mapper, TiledMapper, WorldEditor, редактор NPC, сервер |
| Content/proto | Server/proto | CritterProtoEditor, ObjectEditor, WorldEditor, сервер |
| Content/text | Server/text | CritableEditor, ObjectEditor, WorldEditor, сервер |
| Content/assets | Client/data | ClientGL, MapperGL, попередній перегляд портретів |
| Config/{Client,Mapper,Server} | Client, Mapper, Server | StageGame.ps1 бере файли .cfg і .txt для відповідної ролі |
| Content/config | Server/config | Серверні скрипти |
| Content/data | Server/data | Сервер і редактори |
| Scripts/{Server,Client,Mapper,Shared} та Scripts/scripts.cfg | Server/scripts | ScriptSources.ps1 бере scripts.cfg і файли .fos, .h, .header тільки з дерева Scripts. Компілятор і DLL додаються окремо |
| Content/mapper | Mapper/data | MapperGL та його плагіни |
| Content/fallout.dat | Client/fallout.dat | Клієнт і Mapper |

Для зміни у репозиторії відкрий файл у Content або перенеси туди перевірений результат із робочої копії. Автоматичного зворотного копіювання немає. Ключі маніфесту відносні до Server. Клієнтські ресурси копіюються окремо без захисту маніфестом.

## Локальні дані компонентів

Шляхи нижче відносні до кореня інсталяції. У тестах кожна копія сервера має власний світ.

| Компонент | Файли та каталоги | Хто ними керує |
| --- | --- | --- |
| Server | `Server/save/`, зокрема `clients/` і `bans/`, `Server/save-backups/` | Сервер записує світ. [Restore-World.ps1](../Tools/WorldRecovery/Restore-World.ps1) шукає резервні копії відносно своєї папки |
| Server | `Server/Server.cfg`, `Server/FOnlineServer.log` | Сервер і його діагностика |
| Client | `Client/Engine.cfg`, `Client/Client.cfg`, `Client/clientlogs/`, `Client/data/cache/` | ClientGL і FOConfig |
| Mapper | `Mapper/Mapper.cfg`, `Mapper/Mapper.log` | MapperGL. Карти відкриває з налаштованого дерева Server |
| Tools | `Tools/<програма>/` | Окремі утиліти зберігають власну конфігурацію. Шляхи редагованих даних наведено в [карті інструментів](TOOLS-INTEGRATION.md) |

[FileManager.cpp](../foclassic/Source/Shared/FileManager.cpp) визначає шляхи збережень і кешу. Каталоги світу та резервних копій не входять до маніфесту постачання. Відновлення світу перевіряємо на ізольованій копії.

## Початковий аудит

База аудиту — `f32ffaf`. Нижче наведено висновки з коду. Фактичне завантаження DLL процесами не вимірювали.

| Маршрут | Доказ і наслідок |
| --- | --- |
| Джерела → збірка x64 | [Кореневий CMake](../CMakeLists.txt) підключає рушій та розширення. Ціль `x64-tools` збирає також ClientGL, MapperGL, Server і ASCompiler. Назва цілі не означає збірку всіх редакторів |
| Готова гра → runtime | `Deploy.bat` без аргументів бере EXE та DLL з `Game`. Для Release бере їх з `build/x64/foclassic/Source` та `build/x64/Source/Extensions`. В обох режимах FOConfig надходить із `Game/Client` |
| Пакет → копії в дереві джерел | `cmake/SyncPrebuilt.cmake:3–27` порівнює копії з пакетом і записує їх за умови UPDATE. `cmake/ToolFolders.cmake` у гілці PUBLISH окремо копіює FOConfig. Перевіряти обидва маршрути перед видаленням EXE |
| Скрипт → DLL | `broadcast.fos:34` прив’язує String_ReplaceText до Utils.dll. `Source/Engine/Scripting/Script.cpp:523–555` додає суфікс 64 і розширення платформи, для клієнта окремо перетворює шлях. [CMake розширень](../Source/Extensions/CMakeLists.txt) задає імена восьми DLL, зокрема Utils64.dll |
| Mapper → клієнт і сервер | `Config/Mapper/Mapper.cfg:7,12` задає сусідні Client і Server. `Source/Mapper/Mapper.cpp:135,175–177,196,293–312` перемикає шлях FileManager. Зміна одного шляху вплине лише на частину завантажень |

## Спільна підготовка середовищ

[StageGame.ps1](../cmake/StageGame.ps1) отримує профіль, каталог призначення, порт і каталог DLL. Його викликають Deploy.bat та [StageGame.cmake](../tests/StageGame.cmake). Для кожного середовища з серверними даними [DeployServerData.ps1](../cmake/DeployServerData.ps1) веде окремий маніфест у корені цього середовища. Для Client і Mapper діє спільне копіювання data без cache. Наявні кореневі конфігурації зберігаються, тож новий порт застосовується лише при створенні конфігурації.

| Середовище | Політика підготовки |
| --- | --- |
| Звичайне розгортання | Після аудиту Deploy.bat передає сім каталогів сервера до [DeployServerData.ps1](../cmake/DeployServerData.ps1). [Правила конфліктів](REFACTORING.md) діють лише для цих даних. Ресурси Client і Mapper копіює robocopy |
| Сервер тестів | Server у корені dest, порт 2239 або 2242 для ASan. stability_port має пріоритет. Копіюються DLL і Restore-World.ps1 |
| Mapper тестів | Три сусідні папки. Порти вихідних конфігурацій збережено. Локально змінені карти захищено, чисті оновлюються |
| Клієнт тестів | Client у корені dest, тестовий порт і заголовок вікна для нової конфігурації |
| Перевірка AngelScript | [CheckTargets.cmake](../cmake/CheckTargets.cmake) передає вихідні скрипти до `tests/CheckScriptsX64.cmake` у script-check. `Check-Scripts.bat:3–14` використовує розгорнуті файли |

Виконувані файли вибирає відповідний сценарій запуску збірки. Діагностику ASan додає CMake. Маніфест описує версії джерел. Зняті з постачання серверні файли й пов’язані кеші переходять до архіву поруч із маніфестом за [правилами оновлення](REFACTORING.md).
