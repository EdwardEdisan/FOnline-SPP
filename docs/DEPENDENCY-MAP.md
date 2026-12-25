# Як файли потрапляють у гру

База аудиту — `f32ffaf`. Нижче наведено висновки з коду. Фактичне завантаження DLL процесами не вимірювали.

| Маршрут | Доказ і наслідок |
| --- | --- |
| Джерела → збірка x64 | Кореневий `CMakeLists.txt:29–30,71` підключає рушій та розширення. Ціль `x64-tools` збирає також ClientGL, MapperGL, Server і ASCompiler. Назва цілі не означає збірку всіх редакторів |
| Готова гра → runtime | `Deploy.bat:4–20,38–43` без аргументів бере EXE та DLL з `PReloaded/x64`. Для Release бере їх з `build/x64/foclassic/Source` та `build/x64/PReloaded/Server/extensions`. В обох режимах FOConfig надходить із `PReloaded/Client` |
| Пакет → копії в дереві джерел | `cmake/SyncPrebuilt.cmake:3–27` порівнює копії з пакетом і записує їх за умови UPDATE. `cmake/ToolFolders.cmake` у гілці PUBLISH окремо копіює FOConfig. Перевіряти обидва маршрути перед видаленням EXE |
| Скрипт → DLL | `broadcast.fos:34` прив’язує String_ReplaceText до Utils.dll. `foclassic/Source/Script.cpp:523–555` додає суфікс 64 і розширення платформи, для клієнта окремо перетворює шлях. `PReloaded/Server/extensions/CMakeLists.txt:12–24` задає імена восьми DLL, зокрема Utils64.dll |
| Mapper → клієнт і сервер | `PReloaded/Mapper/Mapper.cfg:7,12` задає сусідні Client і Server. `foclassic/Source/Mapper.cpp:145–146,186–188,207,304–323` перемикає шлях FileManager. Зміна одного шляху вплине лише на частину завантажень |

## Спільна підготовка середовищ

[StageGame.ps1](../cmake/StageGame.ps1) отримує профіль, каталог призначення, порт і каталог DLL. Його викликають Deploy.bat та [StageGame.cmake](../tests/StageGame.cmake). Для кожного середовища з серверними даними [DeployServerData.ps1](../cmake/DeployServerData.ps1) веде окремий маніфест у корені цього середовища. Для Client і Mapper діє спільне копіювання data без cache. Наявні кореневі конфігурації зберігаються, тож новий порт застосовується лише при створенні конфігурації.

| Середовище | Політика підготовки |
| --- | --- |
| Звичайне розгортання | Після аудиту Deploy.bat передає сім каталогів сервера до [DeployServerData.ps1](../cmake/DeployServerData.ps1). [Правила конфліктів](REFACTORING.md) діють лише для цих даних. Ресурси Client і Mapper копіює robocopy |
| Сервер тестів | Server у корені dest, порт 2239 або 2242 для ASan. stability_port має пріоритет. Копіюються DLL і Restore-World.ps1 |
| Mapper тестів | Три сусідні папки. Порти вихідних конфігурацій збережено. Локально змінені карти захищено, чисті оновлюються |
| Клієнт тестів | Client у корені dest, тестовий порт і заголовок вікна для нової конфігурації |
| Перевірка AngelScript | `CMakeLists.txt:112–128` передає вихідні скрипти до `tests/CheckScriptsX64.cmake` у script-check. `Check-Scripts.bat:3–14` використовує розгорнуті файли |

Виконувані файли вибирає відповідний сценарій запуску збірки. Діагностику ASan додає CMake. Маніфест описує версії джерел. Зняті з постачання серверні файли й пов’язані кеші переходять до архіву поруч із маніфестом за [правилами оновлення](REFACTORING.md).
