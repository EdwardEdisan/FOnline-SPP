# Структура SPP перед перенесенням

Статичний аудит робочого дерева на базі `f32ffaf`. [Архітектура](ARCHITECTURE.md) описує ціль. Тут перелічено межі перенесення. Для кожної групи спершу зберігаємо знайоме розташування у готовій інсталяції. Це дозволить окремо перевірити зміни джерел і зміни шляхів під час запуску.

| Поточне джерело | Ціль | Що розділити перед переміщенням |
| --- | --- | --- |
| `foclassic/Source` | Engine, Client, Server, Mapper | [Нативні файли й залежності цілей CMake](NATIVE-AUDIT.md) |
| `Source/Engine/Core` | Client, Mapper, Server, ASCompiler, FOCmd | App.cpp, ConfigFile, IniParser, Log, ConstantsManager, MsgFiles та Utils. Window використовують три ігрові програми. DataMask потрібен ClientGL і Server. Заголовок App.h належить бібліотеці Shared |
| `Source/Engine/Scripting` | Client, Mapper, Server, ASCompiler | Виконання скриптів, реєстрацію API, обробку прагм і пул контекстів. ScriptBind.cpp задає порядок реєстрації, а Bindings/*.inl містять прив’язки за групами API |
| `Source/Engine/World` | Client, Mapper, Server | Item, ItemManager і CritterType для трьох ролей. FOCmd використовує Item.h. CraftManager потрібен ClientGL і Server. CritterManager і CritterData.h для MapperGL і Server. ProtoMap і Deprecated для роботи з картами. HexManager, CritterCl та ItemHex для відображення. Збереження світу залишається відповідальністю сервера |
| `Source/Engine/Resources` | Client, Mapper | ResourceManager, кеш анімацій та підготовку кадрів |
| `Source/Engine/Graphics` | Client, Mapper, Tools | Рендеринг ClientGL та MapperGL. Редактори портретів використовують F2Palette.h |
| `Source/Engine/Input` | Client, Mapper | Зіставлення клавіш, стан модифікаторів і редагування тексту |
| `Source/Engine/Network` | Client, Server | Мережевий код, пакування команд у Access, буфери та NetProtocol.h для генерації CMake.Net.h |
| `Source/Client` | Client | Точку входу, інтерфейс, шрифти, звук і журнал квестів ClientGL. Читання INI, підготовка та звільнення ресурсів інтерфейсу належать [ClientInterfaceInit.cpp](../Source/Client/ClientInterfaceInit.cpp). [Інвентар](../Source/Client/ClientInterfaceInventory.cpp) і [контейнери](../Source/Client/ClientInterfaceContainers.cpp) мають окремі файли |
| [Client.cpp](../Source/Client/Client.cpp) | ClientGL | Запуск, головний цикл і завершення. ClientWindow відповідає за вікно, вихід, журнал та знімки екрана |
| ClientKeyboard, ClientMouse, ClientScroll | ClientGL | Введення, координати курсора, прокручування списків та карти |
| ClientActions, ClientCritters, ClientRegistration | ClientGL | Черга й виконання дій, персонажі, перевірка реєстрації |
| ClientEffects, ClientAnimations, ClientMedia, ClientText | ClientGL | Ефекти екрана, анімація, звук, відео та форматування тексту |
| [ClientScripts.cpp](../Source/Client/ClientScripts.cpp) | ClientGL | Завантаження та виклики AngelScript. Методи SScriptFunc розподілено за темами між ClientScriptCritters, ClientScriptItems, ClientScriptMap, ClientScriptMessages, ClientScriptInterface, ClientScriptGraphics та ClientScriptUtils. ClientScriptError.h задає спільну обробку помилок |
| [ClientNetSend.cpp](../Source/Client/ClientNetSend.cpp) | ClientGL | Методи Net_Send* формують вихідні повідомлення. |
| [ClientNetTransport.cpp](../Source/Client/ClientNetTransport.cpp) | ClientGL | Підключення, обмін через сокет, розпакування вхідних даних і відключення. ParseSocket передає отримані повідомлення в NetProcess |
| [ClientNetReceive.cpp](../Source/Client/ClientNetReceive.cpp) | ClientGL | NetProcess спрямовує повідомлення до обробників ClientNet*.cpp. Session обробляє сеанс, Critters персонажів, Items предмети й бартер, Messages текст і діалоги, Maps карти, Effects бойові події та звук, Data оновлення даних і журналу квестів |
| [ClientInterface.cpp](../Source/Client/ClientInterface.cpp) | ClientGL | Перемикання екранів і виклик скриптових обробників. Файли ClientInterface*.cpp в цьому ж каталозі згруповано за екраном або функцією. Console відповідає за консоль, Hud за панель та індикатори, Game за ігрове поле й введення, Cursor та ContextMenu за курсор і контекстні дії. LocalMap і Worldmap містять карти |
| `PReloaded/Client` | Client, Content | Конфігурацію клієнта й ресурси, які також відкривають Mapper та попередній перегляд NPC |
| `Source/Server` | Server | Точку входу, обробники, карти, NPC, діалоги й збереження світу. Серверний API AngelScript згруповано в ServerScript*.cpp за предметною областю, зокрема ServerScriptItems.cpp, ServerScriptCritter.cpp і ServerScriptMap.cpp |
| `Source/ASCompiler` | ASCompiler | Точку входу та заголовок компілятора AngelScript |
| `Source/Mapper` | Mapper | MainMapper.cpp запускає редактор, Mapper.cpp керує його життєвим циклом. Введення обробляють MapperKeyboard і MapperMouse, редагування об’єктів — MapperObjects, MapperSelection і MapperProperties. Прив’язки AngelScript розміщено в MapperScript*.cpp |
| `PReloaded/Mapper` | Mapper | Власні дані й відносні посилання на два сусідні каталоги |
| `Scripts/Mapper` | Mapper | Власні модулі й допоміжні файли Mapper. Під час розгортання потрапляють до Server/scripts |
| `Scripts/Client` | Client | Клієнтські модулі та включення. Вкладені імена client/ збережено для імпортів |
| `Scripts/Server` | Server | Серверні правила та групи [AI, Combat, Locations, Maps, NPC, Quests](SCRIPT-MODULES.md) |
| `Scripts/Shared` | Кілька ролей | Спільні модулі й заголовки. Реєстрації див. у [scripts.cfg](../Scripts/scripts.cfg) |
| `PReloaded/Server/scripts` | Пакування | Компілятор, бібліотеки, файли проєктів і допоміжні команди |
| `Source/Extensions` | Компоненти за ціллю DLL | Загальні заголовки та файли, зібрані для кількох цілей, залишити в одному місці |
| `Content/{dialogs,maps,proto,text}`, `PReloaded/Server/data` | Content і Server | Для кожного формату визначити власника запису та всіх читачів |
| [Game/](../Game/README.md) | Готова гра | Клієнт із FOConfig, сервер із ASCompiler, Mapper і згруповані інструменти. Джерела редагуємо поза Game |
| `Tools/` та пакети `PReloaded/Tools/` | Tools | Відокремити код редакторів, спільні бібліотеки, шаблони конфігурацій і відстежувані бінарники |
| `PReloaded/x64` | Пакет готових компонентів | Зберегти відтворюваний швидкий запуск, поки не визначено спосіб постачання |
| Кореневі BAT, `cmake`, `tests` | Інфраструктура й тести | Винести спільний перелік ресурсів, залишити окремі правила портів, діагностики та оновлення |

Каталоги `other/` і `third_party/` не класифіковано як зайві. Аудит основних маршрутів x64 не доводить, що окремі ресурси, залежності чи старі утиліти можна видалити. Вміст архівів і сценарії x86 потребують окремої інвентаризації перед зміною.

Див. [маршрути збірки](DEPENDENCY-MAP.md), [редактори](TOOLS-INTEGRATION.md) і [порядок робіт](REFACTORING.md).
