---
name: engine-development
description: Розробка C++ у FOClassic і нативних розширень SPP. Використовуй для змін API AngelScript, ABI x64, серіалізації світу, мережі, файлової системи та спільного рендерингу. Для правил гри наявними засобами обирай angelscript-development.
---

# Рушій та нативний API

## Визначити межу зміни

Знайди реальну ціль у [CMakeLists.txt](../../../CMakeLists.txt) та відповідному підпроєкті. Нативні файли ролей шукай у [Source](../../../Source/) за назвою ролі, зокрема [Client](../../../Source/Client/), [Server](../../../Source/Server/) і [Mapper](../../../Source/Mapper/). Точка входу компілятора й власний заголовок розміщені в [Source/ASCompiler](../../../Source/ASCompiler/). Для [ResourceManager](../../../Source/Engine/Resources/) перевір кеш анімацій у ClientGL і MapperGL через `--CheckGraphicsResources`. Для [графіки](../../../Source/Engine/Graphics/) перевір параметри SpriteManager.cpp у кореневому CMake. Після зміни F2Palette.h або її шляху перевір також Tools/Build.bat. Мережевий код і NetProtocol.h містяться в [Source/Engine/Network](../../../Source/Engine/Network/). Після зміни протоколу перевір генерацію CMake.Net.h і збирання обох цілей ClientGL та Server. Для ще не перенесених компонентів звір фактичний шлях із CMake. У [foclassic/Source](../../../foclassic/Source/) один файл може компілюватися для кількох процесів з різними визначеннями. Простеж виклик від точки входу до зміни стану. Для специфічної операції гри перевір [розширення](../../../Source/Extensions/) перед розширенням спільного API.

## Перевірити контракт

- Для AngelScript зістав оголошення скрипта, прив’язку в [Bindings](../../../Source/Engine/Scripting/Bindings/) і порядок реєстрації в [ScriptBind.cpp](../../../Source/Engine/Scripting/ScriptBind.cpp) або `#pragma bindfunc`, нативну реалізацію та назву DLL, яку формує Script::LoadDynamicLibrary. Перевір роль, тип повернення, посилання, власника об’єкта й термін життя після перезавантаження.
- Для x64 розрізняй вказівник, розмір у пам’яті та ширину поля у файлі або пакеті. Зістав зміни зі структурами в `tests/*ABI64.h` і [WorldLayoutX64.h](../../../tests/WorldLayoutX64.h). Зміну формату погодь між читачем і записувачем поточної версії. Документуй наслідки для наявних даних.
- Для шляхів простеж `Shared/FileManager.cpp`, місця прямого відкриття файлів, робочий каталог процесу, розгортання та відновлення. Наприклад, зміна PATH_SERVER_SAVE зачіпає клієнтські записи, резервні копії та [Restore-World.ps1](../../../Tools/WorldRecovery/Restore-World.ps1).

## Доказ результату

Збери зачеплені компоненти з відповідними DLL за [build-deploy](../build-deploy/SKILL.md). Запусти `.\Check-x64.bat Release` із кореня та відтвори конкретний виклик на локальній збірці. Для стану світу перевір цикл запису, перезапуску й відновлення на копії за [testing](../testing/SKILL.md). Для спільної графіки перевір ClientGL і MapperGL. У висновку вкажи, які процеси фактично виконали змінений код.
