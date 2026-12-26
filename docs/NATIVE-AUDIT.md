# Нативний код SPP у Release x64

Аудит робочого дерева на базі `91af77a`. Джерела та цілі залишаються на чинних місцях. Цільові каталоги нижче відповідають [архітектурі](ARCHITECTURE.md).

## Межі обліку

[Інвентаризація](native-inventory.csv) охоплює 923 відстежувані файли. Поле CompiledBy містить цілі, які за build.ninja безпосередньо компілюють файл, включно з ресурсами. IncludedBy містить цілі з чинним записом Ninja про пряму або транзитивну залежність. Це не перелік бібліотек компонування. Роздільник імен цілей — `|`.

- 155 файлів передано компіляторам, 177 знайдено серед включень. Два файли входять в обидві групи. Разом 330 унікальних входів.
- У вибірці 557 файлів foclassic/Legacy. У цьому графі Release не виявлено їх компіляції чи включення. Порожні колонки не дають підстав видаляти файли. Залишаються інші платформи, редактори, генератори та ручні збірки.
- Враховано відстежувані C, C++, заголовки, ASM, RC і додаткові файли, прочитані компілятором, зокрема п’ять .fos. Зовнішні залежності в build/_deps, згенеровані заголовки, готові програми без джерел і керований код Tools не належать до цієї кількості.
- Для WorldSave.cpp є правило компіляції, але відсутній успішний запис залежностей. Після зміни CMake або заголовків потрібна нова збірка. Наявність правила не доводить успішної компіляції.

Для відтворення з кореня в Windows PowerShell після Release-збірки скористайся [GetNativeInventory.ps1](../tests/GetNativeInventory.ps1). Скрипт читає Git, кеш CMake, build.ninja і результат ninja -t deps. Перевір попередження про пропущені записи перед оновленням CSV.

```powershell
Set-ExecutionPolicy Bypass -Scope Process -Force
$rows = & ./tests/GetNativeInventory.ps1
$rows | Export-Csv build/native-inventory.csv -NoTypeInformation -Encoding UTF8
Compare-Object (Import-Csv docs/native-inventory.csv) $rows -Property Source,CompiledBy,IncludedBy
```

## Розподіл джерел

У корені [foclassic/Source](../foclassic/Source/CMakeLists.txt) залишилося 24 файли C і C++. Три перенесено в [Source/Engine/World](../Source/Engine/World/). ResourceManager.cpp перенесено в [Source/Engine/Resources](../Source/Engine/Resources/). Сім перенесено в [Source/Engine/Graphics](../Source/Engine/Graphics/). Keyboard.cpp перенесено в [Source/Engine/Input](../Source/Engine/Input/). Два файли перенесено в [Source/Engine/Network](../Source/Engine/Network/). Сімнадцять перенесено в [Source/Server](../Source/Server/), вісім в [Source/Client](../Source/Client/), два в [Source/Mapper](../Source/Mapper/) і один у [Source/ASCompiler](../Source/ASCompiler/). У таблиці враховано участь у трьох ігрових програмах. Інші споживачі вказані окремо.

| Споживачі | Файли | Запропоноване місце та межа |
| --- | ---: | --- |
| ClientGL | 8 | Source/Client. MainClient, Client, інтерфейс, шрифти, звук і журнал квестів |
| Server | 17 | Source/Server. Серверні обробники, NPC, діалоги, карти, планування. ServerPng.c також потрібен ServerPngX64 |
| MapperGL | 2 | Source/Mapper. MainMapper.cpp та Mapper.cpp |
| ClientGL і MapperGL | 12 | Keyboard перенесено в Source/Engine/Input. Сім графічних модулів перенесено в Source/Engine/Graphics. ResourceManager перенесено в Source/Engine/Resources. HexManager, CritterCl та ItemHex перенесено в Source/Engine/World |
| ClientGL і Server | 5 | Network і BufferManager перенесено в Source/Engine/Network. Access, CraftManager і DataMask залишаються у foclassic/Source |
| MapperGL і Server | 3 | Source/Engine. CritterManager, ProtoMap і Deprecated. Окремо перевірити читання й запис карт |
| Усі три програми | 17 | Source/Engine. Частина файлів також потрібна ASCompiler, ScriptBindDummy та FOCmd |
| Лише ASCompiler | 1 | Source/ASCompiler. MainASCompiler.cpp |
| Без цілі | 1 | Client_Font.cpp порожній. Залишити до етапу 7 |

Окремо існує [Shared](../foclassic/Source/Shared/CMakeLists.txt) із 22 одиницями компіляції. Цю бібліотеку вже використовують програми та інструменти. Для 17 спільних файлів з кореня слід враховувати різні параметри цілей — FOCLASSIC_CLIENT, FOCLASSIC_MAPPER, FOCLASSIC_SERVER, FOCLASSIC_SCRIPT_COMPILER та SCRIPT_MULTITHREADING. Спочатку зберігаємо компіляцію для кожної цілі. Об’єднання об’єктного коду потребує порівняння визначень, заголовків та ABI.

## Залежності, які впливають на перенесення

1. [Кореневий CMake](../CMakeLists.txt) формує x64-tools із ClientGL, MapperGL, Server, ASCompiler, PReloadedDLLs і AngelScriptX64. Визначення SPP_GRAPHICS_TESTS прив’язано до шляхів MainClient.cpp, MainMapper.cpp та SpriteManager.cpp. У [CMake програм](../foclassic/Source/CMakeLists.txt) є обхід BUILDSYSTEM_TARGETS поточного каталогу. Після переходу на add_subdirectory необхідно явно застосувати спільні параметри, ресурси й копіювання до кожної цілі.
2. [Генератор](../foclassic/CMakeLists.txt) читає [NetProtocol.h](../Source/Engine/Network/NetProtocol.h) для створення CMake.Net.h. Зміни протоколу відстежує властивість каталогу CMAKE_CONFIGURE_DEPENDS. Заголовки розширень беруться з каталогу Headers під час збірки. Слід зберегти генерацію перед компіляцією розширень.
3. ScriptBind.cpp і ScriptUtils.cpp компілюються також у ScriptBindDummy, з якою компонуються Server і ASCompiler. App.cpp використовує ще й FOCmd. tests/AngelScriptX64.cpp включає ScriptContextPool.h за відносним шляхом. Заголовки ABI в tests читають як програми, так і DLL.
4. [Tools/Build.bat](../Tools/Build.bat) вбудовує [F2Palette.h](../Source/Engine/Graphics/F2Palette.h) як Palette.h у редактори з CritterPreview.cs. У Ninja видно лише ClientGL і MapperGL. Потрібна перевірка редакторів після зміни цього шляху.
5. CheckWorldX64.cmake, CheckServerStability.cmake, TestContent.ps1 і TestCarTransfer.ps1 використовують шлях вихідних EXE під build/x64/foclassic/Source. MeasureEngineWarnings.cmake фільтрує діагностику за старим шляхом джерел. Фізичне перенесення джерел і зміна каталогу бінарників мають різні наслідки.

## Розширення та запуск

[Вісім цілей DLL](../PReloaded/Server/extensions/CMakeLists.txt) отримують суфікс 64. Наприклад, [utils_h.fos](../Scripts/Server/utils_h.fos#L301) оголошує Location::IsTCTown, [ProtoMapEx.cpp](../PReloaded/Server/extensions/Utils/ProtoMapEx.cpp#L151) експортує Location_IsTCTown, [Script.cpp](../foclassic/Source/Script.cpp#L523) формує ім’я DLL, завантажує її і шукає DllMainEx. Спостереження завантаження не доводить виклик кожного експорту.

| Роль CMake | Розширення |
| --- | --- |
| SERVER | Utils, parameters, check_look, online_stats, IntellisenseCreator |
| CLIENT | client_utils, client_parameters |
| MAPPER | MapperUtils |

- client_utils та MapperUtils текстово включають Utils/AngelScript.cpp. client_parameters і online_stats включають parameters/parameters.cpp. Файл buffer_lazy/buffer_lazy.cpp безпосередньо компілюють Utils і client_utils. Під час поділу розширень кожен такий шлях потребує окремої перевірки.
- У новому ізольованому пакеті Server завантажив усі вісім DLL із Server/scripts, MapperGL завантажив MapperUtils64.dll звідти ж і відкрив ares_enter. SHA-256 спостережених DLL збіглися з файлами збірки. Server, MapperGL і графічний запуск ClientGL завершилися з кодом 0.
- Окремо виконано вхід через тестовий QaGL із копією світу. Процес завантажив scripts.client_utils64.dll та scripts.client_parameters64.dll з Client/data/cache/localhost.36255. Контрольні суми обох файлів збіглися з Release. Тестовий клієнт і сервер завершилися з кодом 0. Фактичне завантаження цих DLL звичайним ClientGL під час входу не перевірялося.

## Окремий збій FOCmd

У середовищі vcvars64 виконано `cmake --build --preset release-x64 --target FOCmd`. Збірка зупинилась у [WorldSave.cpp](../foclassic/Source/Cmd/ShowWorld/WorldSave.cpp#L94) із C2338 для LocationV1, CritterV1, ItemV1, AnyDataV1 та TimeEventV1. Журнал — build/native-cmd.log. Ця ціль не входить до x64-tools. Потрібно відрізнити структури в пам’яті від полів на диску та перевірити читання копії світу. Перевірки розмірів і формат збережень залишено без змін.

## Перша зміна етапу 6

У [cmake](../foclassic/Source/cmake/) файл CommonSources.cmake містить спільні списки джерел. Файли ClientGL.cmake, MapperGL.cmake, Server.cmake і ASCompiler.cmake визначають джерела, бібліотеки та параметри кожної програми. Через include() цілі залишаються в каталозі foclassic/Source, де спільний цикл додає ресурси та копіювання. Команди Ninja для чотирьох цілей до й після поділу збіглися. Окремі інкрементальні збірки Release x64 і Check-x64.bat Release пройшли.

До Source/Mapper перенесено MainMapper.cpp, Mapper.cpp, Mapper.h і ResourceMapper.h. Каталог заголовків доступний лише цілі MapperGL. F2Palette.h також використовує ClientGL. Після оновлення шляхів у всіх 923 записах збережено склад споживачів. MapperGL відкрив ares_enter, зберіг копію через SaveMap і повторно відкрив її.

До Source/Client перенесено вісім файлів C++ і шість заголовків. Каталог заголовків доступний лише ClientGL. VersionInfo.rc отримує ResourceClient.h і ResourceMapper.h через каталоги відповідних цілей. Після перенесення збіглися всі 923 записи інвентаризації з урахуванням нових шляхів. ClientGL і MapperGL пройшли графічні перевірки в ізольованій інсталяції. MapperGL відкрив ares_enter.

До Source/Server перенесено 17 файлів C і C++ та 11 заголовків. ServerPngX64 компілює той самий ServerPng.c. Scores.h використовує лише сервер. AI.h, Debugger.h, LogFile.h і ThreadSync.h мають інших споживачів і залишаються у foclassic/Source.

Після перенесення сервера збіглися 923 записи інвентаризації з урахуванням нових шляхів. Check-x64.bat Release пройшов разом із ServerPngX64. Ізольований сервер створив world0001.fo. CheckWorldX64.cmake завантажив копію, а після перезапуску прочитав новий world0002.fo. Обидва запуски завершились штатно.

MainASCompiler.cpp і ASCompiler.h перенесено в Source/ASCompiler. ScriptPragmas.cpp залишається спільним і отримує доступ до заголовка лише під час збірки ASCompiler. Усі 923 записи інвентаризації збіглися з урахуванням нових шляхів. Check-x64.bat Release перевірив 311 серверних, 61 клієнтський та 13 модулів Mapper.

Після перенесення Network, BufferManager і NetProtocol.h SHA-256 згенерованого CMake.Net.h не змінився. Усі 923 записи інвентаризації збіглися з урахуванням нових шляхів. Check-x64.bat Release пройшов разом із перевіркою буферів. В ізольованій інсталяції ClientGL підключився до локального Server і завантажив скрипти під час оновлення кешу.

Після перенесення Keyboard.cpp і Keyboard.h у Source/Engine/Input залежності всіх 923 файлів збіглися з урахуванням нових шляхів. Обидві програми пройшли CheckKeyboard у [GraphicsResourcesX64.h](../tests/GraphicsResourcesX64.h) та графічний запуск. MapperGL відкрив ares_enter. Тест викликає функції Keyb безпосередньо й не перевіряє доставку подій від ОС.

Після перенесення семи файлів C++ і десяти заголовків у Source/Engine/Graphics усі 923 записи інвентаризації збіглися з урахуванням нових шляхів. ClientGL і MapperGL у Release x64 пройшли перевірки масштабу, SPR і пікселів сцени при 1024×768 та 1920×1080 з увімкненим CheckShaders. MapperGL також пройшов перевірку камери на landersp_Gate. ToolsTest перевірив PNG, FRM та резервне зображення. Для 846 із 861 прототипу знайдено прев’ю.

Після перенесення ResourceManager збіглися всі 923 записи інвентаризації з урахуванням нових шляхів. ClientGL і MapperGL пройшли CheckAnimations і CheckSpriteCache, перевірки масштабування, пікселів SPR і сцени при 1024×768 та 1920×1080. MapperGL перевірив камеру на landersp_Gate.

Після перенесення HexManager, CritterCl і ItemHex збіглися 923 записи інвентаризації з урахуванням нових шляхів. На копії ares_enter після збереження й повторного відкриття збіглися типи, PID та координати 11 545 об’єктів. ClientGL і MapperGL пройшли перевірки масштабу, SPR та сцени при 1024×768 і 1920×1080. MapperGL перевірив камеру на landersp_Gate. Повні кадри 1920×1080 відрізнялися на 1 278 пікселів між збірками та на 1 315 між двома запусками нової збірки. Причину відмінностей не встановлено.

Далі розділяти спільні підсистеми та DLL. Великі ClientInterface.cpp, Client.cpp, Mapper.cpp, ServerScript.cpp і ScriptBind.cpp розбивати за відповідальністю окремими змінами.
