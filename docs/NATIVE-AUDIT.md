# Нативний код SPP у Release x64

Аудит робочого дерева на базі `91af77a`. Джерела та цілі залишаються на чинних місцях. Цільові каталоги нижче відповідають [архітектурі](ARCHITECTURE.md).

## Межі обліку

[Інвентаризація](native-inventory.csv) охоплює 461 відстежуваних файлів. Поле CompiledBy містить цілі, які за build.ninja безпосередньо компілюють файл, включно з ресурсами. IncludedBy містить цілі з чинним записом Ninja про пряму або транзитивну залежність. Це не перелік бібліотек компонування. Роздільник імен цілей — `|`.

- 237 файлів передано компіляторам, 193 знайдено серед включень. Два файли входять в обидві групи. Разом 428 унікальних входів.
- Після вилучення Legacy з індексу вибули 557 файлів без споживачів Release. У Game/Server/scripts залишилися два заголовки без участі в нативній компіляції. Три заголовки IntelliSense вилучено з пакета. Склад 428 входів збірки зберігся.
- Враховано відстежувані C, C++, заголовки, ASM, RC і додаткові файли, прочитані компілятором, зокрема п’ять .fos. Зовнішні залежності в build/_deps, згенеровані заголовки, готові програми без джерел і керований код Tools не належать до цієї кількості.
- Після перевірки Release x64 Ninja має запис залежностей WorldSave.cpp. Для повної інвентаризації запускай Check-x64.bat Release, який також збирає FOCmd.

Для відтворення з кореня в Windows PowerShell після Release-збірки скористайся [GetNativeInventory.ps1](../tests/GetNativeInventory.ps1). Скрипт читає Git, кеш CMake, build.ninja і результат ninja -t deps. Перевір попередження про пропущені записи перед оновленням CSV.

```powershell
Set-ExecutionPolicy Bypass -Scope Process -Force
$rows = & ./tests/GetNativeInventory.ps1
$rows | Export-Csv build/native-inventory.csv -NoTypeInformation -Encoding UTF8
Compare-Object (Import-Csv docs/native-inventory.csv) $rows -Property Source,CompiledBy,IncludedBy
```

## Розподіл джерел

У корені [foclassic/Source](../foclassic/Source/CMakeLists.txt) більше немає файлів реалізації C і C++. З початкових 66 залишилося 64. Вилучено порожній Client_Font.cpp та модуль SinglePlayer. Перенесено 17 у [Server](../Source/Server/), 8 у [Client](../Source/Client/), 2 у [Mapper](../Source/Mapper/) та 1 у [ASCompiler](../Source/ASCompiler/). Ще 36 розподілено між підсистемами [Engine](../Source/Engine/) — World (10), Graphics (7), Scripting (5), Core (9), Network (3), Input (1) і Resources (1). Таблиця відображає початковий розподіл за участю у трьох ігрових програмах. Інші споживачі вказані окремо.

| Споживачі | Файли | Запропоноване місце та межа |
| --- | ---: | --- |
| ClientGL | 8 | Source/Client. MainClient, Client, інтерфейс, шрифти, звук і журнал квестів |
| Server | 17 | Source/Server. Серверні обробники, NPC, діалоги, карти, планування. ServerPng.c також потрібен ServerPngX64 |
| MapperGL | 2 | Source/Mapper. MainMapper.cpp та Mapper.cpp |
| ClientGL і MapperGL | 12 | Keyboard перенесено в Source/Engine/Input. Сім графічних модулів перенесено в Source/Engine/Graphics. ResourceManager перенесено в Source/Engine/Resources. HexManager, CritterCl та ItemHex перенесено в Source/Engine/World |
| ClientGL і Server | 5 | Network, BufferManager і Access перенесено в Source/Engine/Network, CraftManager у World, DataMask у Core |
| MapperGL і Server | 3 | ProtoMap і Deprecated перенесено в Source/Engine/World. ProtoMap.h також використовує ClientGL. CritterManager та CritterData.h перенесено в Source/Engine/World |
| Усі три програми | 17 | Source/Engine. Частина файлів також потрібна ASCompiler, ScriptBindDummy та FOCmd |
| Лише ASCompiler | 1 | Source/ASCompiler. MainASCompiler.cpp |
| Без цілі | 1 | Порожній Client_Font.cpp вилучено |

Окремо існує [Shared](../foclassic/Source/Shared/CMakeLists.txt) із 22 одиницями компіляції. Цю бібліотеку вже використовують програми та інструменти. Для 17 спільних файлів з кореня слід враховувати різні параметри цілей — FOCLASSIC_CLIENT, FOCLASSIC_MAPPER, FOCLASSIC_SERVER, FOCLASSIC_SCRIPT_COMPILER та SCRIPT_MULTITHREADING. Спочатку зберігаємо компіляцію для кожної цілі. Об’єднання об’єктного коду потребує порівняння визначень, заголовків та ABI.

## Залежності, які впливають на перенесення

1. [Кореневий CMake](../CMakeLists.txt) формує x64-tools із ClientGL, MapperGL, Server, ASCompiler, ScriptExtensions і AngelScriptX64. Визначення SPP_GRAPHICS_TESTS прив’язано до шляхів MainClient.cpp, MainMapper.cpp та SpriteManager.cpp. [Platform.cmake](../foclassic/Source/cmake/Platform.cmake) визначає системні бібліотеки. Кожна програма та ScriptBindDummy явно викликають configure_engine_target з [EngineTarget.cmake](../foclassic/Source/cmake/EngineTarget.cmake). Лише програми викликають copy_engine_program для копіювання EXE та публічних PDB. ASCompiler потрапляє у Tools.
2. [Генератор](../foclassic/CMakeLists.txt) читає [NetProtocol.h](../Source/Engine/Network/NetProtocol.h) для створення CMake.Net.h. Зміни протоколу відстежує властивість каталогу CMAKE_CONFIGURE_DEPENDS. Заголовки розширень беруться з каталогу Headers під час збірки. Слід зберегти генерацію перед компіляцією розширень.
3. ScriptBind.cpp включає 13 файлів [Bindings](../Source/Engine/Scripting/Bindings/) для ClientGL, MapperGL, Server і ScriptBindDummy. Їх компілюють у складі ScriptBind.cpp зі спільними макросами ролі та станом реєстрації. ScriptBind.cpp і ScriptUtils.cpp компілюються також у ScriptBindDummy, з якою компонуються Server і ASCompiler. App.cpp з [Core](../Source/Engine/Core/) використовує ще й FOCmd. Заголовок [App.h](../foclassic/Source/Shared/App.h) залишається у Shared. Log.h також потрібен ScriptBindDummy та FOCmd. tests/AngelScriptX64.cpp включає ScriptContextPool.h за відносним шляхом. Заголовки ABI в tests читають як програми, так і DLL.
4. [Tools/Build.bat](../Tools/Build.bat) вбудовує [F2Palette.h](../Source/Engine/Graphics/F2Palette.h) як Palette.h у редактори з CritterPreview.cs. У Ninja видно лише ClientGL і MapperGL. Потрібна перевірка редакторів після зміни цього шляху.
5. CheckWorldX64.cmake, CheckServerStability.cmake, TestContent.ps1 і TestCarTransfer.ps1 використовують шлях вихідних EXE під build/x64/foclassic/Source. MeasureEngineWarnings.cmake фільтрує діагностику за старим шляхом джерел. Фізичне перенесення джерел і зміна каталогу бінарників мають різні наслідки.

## Розширення та запуск

[Вісім цілей DLL](../Source/Extensions/CMakeLists.txt) отримують суфікс 64. Наприклад, [utils_h.fos](../Scripts/Server/utils_h.fos#L301) оголошує Location::IsTCTown, [ProtoMapEx.cpp](../Source/Extensions/Utils/ProtoMapEx.cpp#L151) експортує Location_IsTCTown, [Script.cpp](../Source/Engine/Scripting/Script.cpp#L523) формує ім’я DLL, завантажує її і шукає DllMainEx. Спостереження завантаження не доводить виклик кожного експорту.

| Роль CMake | Розширення |
| --- | --- |
| SERVER | Utils, parameters, check_look, online_stats, IntellisenseCreator |
| CLIENT | client_utils, client_parameters |
| MAPPER | MapperUtils |

- client_utils та MapperUtils текстово включають Utils/AngelScript.cpp. client_parameters і online_stats включають parameters/parameters.cpp. Файл buffer_lazy/buffer_lazy.cpp безпосередньо компілюють Utils і client_utils. Під час поділу розширень кожен такий шлях потребує окремої перевірки.
- У новому ізольованому пакеті Server завантажив усі вісім DLL із Server/scripts, MapperGL завантажив MapperUtils64.dll звідти ж і відкрив ares_enter. SHA-256 спостережених DLL збіглися з файлами збірки. Server, MapperGL і графічний запуск ClientGL завершилися з кодом 0.
- Окремо виконано вхід через тестовий QaGL із копією світу. Процес завантажив scripts.client_utils64.dll та scripts.client_parameters64.dll з Client/data/cache/localhost.36255. Контрольні суми обох файлів збіглися з Release. Тестовий клієнт і сервер завершилися з кодом 0. Фактичне завантаження цих DLL звичайним ClientGL під час входу не перевірялося.

## FOCmd і читання збережень V1

У [WorldSave.cpp](../foclassic/Source/Cmd/ShowWorld/WorldSave.cpp) перевірки LocationV1, CritterV1, ItemV1, AnyDataV1 та TimeEventV1 враховують вирівнювання в пам’яті x64. Ці об’єкти складаються з окремих полів. Фіксовані розміри записів на диску залишилися без змін. У [WorldSaveDump.cpp](../foclassic/Source/Cmd/ShowWorld/WorldSaveDump.cpp) зміщення слота відраховується від початку Bag із кроком 16 байтів.

Для окремої збірки в середовищі vcvars64 виконай `cmake --build --preset release-x64 --target FOCmd`. Для перевірки копії світу передай її шлях команді `build/x64/foclassic/Source/Cmd/FOCmd.exe ShowWorld`. Вивід може бути великим. Зберігай його у build/.

Ціль check-x64-tools запускає [TestFOCmd.ps1](../tests/TestFOCmd.ps1) на тимчасовому файлі V1. Тест звіряє зміщення ID, двох слотів та кінцевої версії й перевіряє відмову при розбіжності версій. На копії світу тестового сервера додатково звірено 3 864 ID персонажів і 772 800 полів Bag за зміщеннями з дампа.

## Перша зміна етапу 6

У [cmake](../foclassic/Source/cmake/) файл CommonSources.cmake містить спільні списки джерел. Файли ClientGL.cmake, MapperGL.cmake, Server.cmake і ASCompiler.cmake визначають джерела, бібліотеки та параметри кожної програми. Завдяки include() цілі залишаються в каталозі foclassic/Source. Це зберігає шляхи готових програм і область дії властивостей вихідних файлів. Для check-x64-tools і трьох цілей stage-x64-* команди Ninja збіглися до й після реорганізації в Release, Debug, RelWithDebInfo та ASan.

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

Після перенесення ProtoMap і Deprecated пройшов Check-x64.bat Release. Для всіх 923 записів інвентаризації збіглися споживачі. MapperGL зберіг і повторно відкрив копію ares_enter. Для 11 545 об’єктів збіглися типи, PID і координати. Server без готового кешу .fomapb завантажив збережену карту як прототип 100, запустив ігровий цикл і штатно завершив роботу.

CritterType у Source/Engine/World використовують усі три програми. У [CritterTypes.cfg](../Content/data/CritterTypes.cfg#L63) рядки 63 і 145 містять однаковий запис hmjmps з ID 0. InitFromFile рахує 174 записи, а InitFromMsg отримує 173 унікальні типи.

Item і ItemManager перенесено в Source/Engine/World та спільний список джерел ClientGL, MapperGL і Server. Усі 923 записи збіглися з урахуванням нових шляхів. Check-x64.bat Release пройшов. Після збереження копії ares_enter в MapperGL збіглися поля 14 предметів з нормалізацією пробілів. Сервер завантажив копію без кешу, клієнт підключився. FOCmd отримує Item.h через каталог World.

Після перенесення модулів у [Source/Engine/Scripting](../Source/Engine/Scripting/) для 923 файлів збіглися споживачі. Check-x64.bat Release перевірив 311 серверних, 61 клієнтський та 13 модулів Mapper. Перевірка check-script-restart підтвердила відновлення mob з байткоду та нуль невивільнених блоків AngelScript після обох запусків. Контрольні суми завантажених DLL збіглися зі збіркою для восьми бібліотек сервера, MapperUtils64.dll редактора й двох бібліотек клієнта з префіксом scripts.

Після перенесення App.cpp, ConfigFile, IniParser і Log збіглися всі 923 записи залежностей. Check-x64.bat Release перевірив FOCmd та 385 скриптових модулів. У тестовій копії ClientGL прочитав розмір 1280×800 з FOnline.cfg і підключився до Server на порту 36259. MapperGL через ClientName у Mapper.cfg прочитав розмір 1152×768 з CoreTest.cfg і відкрив ares_enter. Журнали підтвердили штатний запуск трьох програм.

Після перенесення ConstantsManager, MsgFiles і Utils у Core збіглися всі 923 записи з урахуванням нових шляхів. У тестовій копії Server завантажив мовний пакет engl. Server і MapperGL прочитали ST_STRENGTH з ParamNames.lst, а ClientGL прочитав art/skilldex/spec_str.png з PictureNames.lst. Після підключення з чистим кешем ClientGL отримав January для GetMsgStr(3, 21). MapperGL повернув той самий текст і відкрив ares_enter.

Після розподілу останніх п’яти модулів збіглися всі 922 записи інвентаризації з урахуванням нових шляхів і вилучення порожнього файла. У тестовій копії Server запустив ігровий цикл, ClientGL підключився та завантажив скрипти, MapperGL відкрив ares_enter. Обидві графічні програми пройшли перевірку масштабу.

Режим --SinglePlayer вилучено разом із міжпроцесною синхронізацією, екраном слотів та мережевою командою збереження і завантаження. У заголовку світу сервер записує нуль у зарезервоване 32-бітне поле перед ігровим часом. Ненульове значення означає непідтримуваний формат. Окремий читач FOCmd зберігає можливість аналізувати старі файли.

У Source/Extensions перенесено всі вісім цілей DLL разом зі спільними заголовками. Після зміни 43 шляхів збіглися всі 922 записи інвентаризації. Контрольні суми восьми DLL у тестовому Server/scripts збіглися зі збіркою Release у build/x64/Source/Extensions.

Серверний API AngelScript розділено на 19 модулів. ServerScript.cpp керує життєвим циклом скриптів і аудитом пам’яті. ServerScriptExternal.cpp готує скрипти клієнта й редактора. ServerScriptSort.h оголошує обидва варіанти SortCritterByDist для ServerScriptVisibility.cpp і ServerScriptMapQueries.cpp.

У [ClientInterfaceInit.cpp](../Source/Client/ClientInterfaceInit.cpp) винесено дев’ять методів FOClient без змін у тілах функцій. Новий файл компілює лише ClientGL. У Release x64 перевірено ініціалізацію інтерфейсу, масштаб і пікселі SPR за 1280×800 з автоматичним масштабом та 1920×1080 з масштабом 125 %.

До ClientInterfaceInventory.cpp перенесено 25 методів інвентарю, використання предметів, поділу стосу й таймера. До ClientInterfaceContainers.cpp перенесено 14 методів для списків предметів та обміну з контейнером. Обидва файли компілює лише ClientGL. Методи бартеру в ClientInterfaceDialog.cpp використовують ті самі списки.

Після поділу ClientInterface.cpp шість методів керують екранами, ще 136 розміщено в 14 окремих файлах ClientGL. Звірено склад коду та порядок рядків у кожному файлі без кінцевих пробілів і роздільників. Тести консолі, індикатора HUD, інвентарю та SPR пройшли за 1280×800 з автоматичним масштабом та 1920×1080 з масштабом 125 %. Карту світу перевірено окремо за 1280×800.

У [ClientNetSend.cpp](../Source/Client/ClientNetSend.cpp) виділено 37 методів Net_Send* зі збереженням їхніх тіл. Спільні дані для ініціалізації та входу зберігаються в приватних статичних полях FOClient. У Release x64 єдиним новим записом інвентаризації став цей файл для ClientGL. Під час запуску з порожнім кешем клієнт підключився до локального сервера й завантажив скрипти.

[ClientNetReceive.cpp](../Source/Client/ClientNetReceive.cpp) містить NetProcess. Усі 63 обробники Net_On* мають виклики в диспетчері. Їхні тіла, чотири допоміжні методи й диспетчер звірено з версією до поділу без кінцевих пробілів. Спільну перевірку помилок читання перенесено в [ClientNetBuffer.h](../Source/Client/ClientNetBuffer.h). Вісім нових файлів реалізації та заголовок потрібні лише ClientGL.

[ClientNetTransport.cpp](../Source/Client/ClientNetTransport.cpp) об’єднує сім методів FOClient, SelectNfds та дві функції для пам’яті zlib. Конструктор FOClient виділяє ComBuf, NetInput за потреби збільшує його, а Finish звільняє після NetDisconnect. NetConnect ініціалізує розпакування. NetDisconnect завершує його, закриває сокет і скидає Bin та Bout. Новий файл компілює лише ClientGL.

У [Client.cpp](../Source/Client/Client.cpp) залишилися ініціалізація, головний цикл, завершення й пов’язаний стан. До індексу додано 19 файлів реалізації та ClientScriptError.h лише для ClientGL. Блоки методів звірено з версією до поділу без кінцевих пробілів. Для 183 методів SScriptFunc спільне значення останньої помилки визначене в ClientScriptError.h як inline-змінна. Сортування за відстанню розміщено поруч з отриманням персонажів у ClientScriptMap.cpp. Великий метод CrittersProcess залишено цілим у ClientActions.cpp для збереження порядку обробки дій.

У Release x64 перевірено інвентар, консоль, індикатор HUD і SPR за 1280×800 з автоматичним масштабом і за 1920×1080 зі 125 %. Окремо перевірено 30 кадрів карти світу. В ізольованій копії клієнт підключився до сервера, отримав скрипти та штатно відключився. MapperGL відкрив ares_enter.
