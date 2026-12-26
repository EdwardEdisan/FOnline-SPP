# Структура SPP перед перенесенням

Статичний аудит робочого дерева на базі `f32ffaf`. [Архітектура](ARCHITECTURE.md) описує ціль. Тут перелічено межі перенесення. Для кожної групи спершу зберігаємо знайоме розташування у готовій інсталяції. Це дозволить окремо перевірити зміни джерел і зміни шляхів під час запуску.

| Поточне джерело | Ціль | Що розділити перед переміщенням |
| --- | --- | --- |
| `foclassic/Source` | Engine, Client, Server, Mapper | [Нативні файли й залежності цілей CMake](NATIVE-AUDIT.md) |
| `Source/Engine/World` | Client, Mapper | HexManager, CritterCl та ItemHex. Збереження світу залишається відповідальністю сервера |
| `Source/Engine/Resources` | Client, Mapper | ResourceManager, кеш анімацій та підготовку кадрів |
| `Source/Engine/Graphics` | Client, Mapper, Tools | Рендеринг ClientGL та MapperGL. Редактори портретів використовують F2Palette.h |
| `Source/Engine/Input` | Client, Mapper | Зіставлення клавіш, стан модифікаторів і редагування тексту |
| `Source/Engine/Network` | Client, Server | Мережевий код, буфери та NetProtocol.h для генерації CMake.Net.h |
| `Source/Client` | Client | Точку входу, інтерфейс, шрифти, звук і журнал квестів ClientGL |
| `PReloaded/Client` | Client, Content | Конфігурацію клієнта й ресурси, які також відкривають Mapper та попередній перегляд NPC |
| `Source/Server` | Server | Точку входу, обробники, карти, NPC, діалоги й збереження світу |
| `Source/ASCompiler` | ASCompiler | Точку входу та заголовок компілятора AngelScript |
| `Source/Mapper` | Mapper | Точку входу, реалізацію і власні заголовки MapperGL |
| `PReloaded/Mapper` | Mapper | Власні дані й відносні посилання на два сусідні каталоги |
| `Scripts/Mapper` | Mapper | Власні модулі й допоміжні файли Mapper. Під час розгортання потрапляють до Server/scripts |
| `Scripts/Client` | Client | Клієнтські модулі та включення. Вкладені імена client/ збережено для імпортів |
| `Scripts/Server` | Server | Серверні правила та групи [AI, Combat, Locations, Maps, NPC, Quests](SCRIPT-MODULES.md) |
| `Scripts/Shared` | Кілька ролей | Спільні модулі й заголовки. Реєстрації див. у [scripts.cfg](../Scripts/scripts.cfg) |
| `PReloaded/Server/scripts` | Пакування | Компілятор, бібліотеки, файли проєктів і допоміжні команди |
| `PReloaded/Server/extensions` | Компоненти за ціллю DLL | Загальні заголовки та файли, зібрані для кількох цілей, залишити в одному місці |
| `Content/{dialogs,maps,proto,text}`, `PReloaded/Server/data` | Content і Server | Для кожного формату визначити власника запису та всіх читачів |
| `Tools/` та пакети `PReloaded/Tools/` | Tools | Відокремити код редакторів, спільні бібліотеки, шаблони конфігурацій і відстежувані бінарники |
| `PReloaded/x64` | Пакет готових компонентів | Зберегти відтворюваний швидкий запуск, поки не визначено спосіб постачання |
| Кореневі BAT, `cmake`, `tests` | Інфраструктура й тести | Винести спільний перелік ресурсів, залишити окремі правила портів, діагностики та оновлення |

Каталоги `other/` і `third_party/` не класифіковано як зайві. Аудит основних маршрутів x64 не доводить, що окремі ресурси, залежності чи старі утиліти можна видалити. Вміст архівів і сценарії x86 потребують окремої інвентаризації перед зміною.

Див. [маршрути збірки](DEPENDENCY-MAP.md), [редактори](TOOLS-INTEGRATION.md) і [порядок робіт](REFACTORING.md).
