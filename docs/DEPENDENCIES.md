# Залежності SPP для Windows

Стан на 24 грудня 2026 року. Збірка з кореня репозиторію через Build.bat використовує C++20, Ninja і статичний CRT MSVC (/MT). Версії та SHA-256 архівів зафіксовані у [cmake/Dependencies.cmake](../cmake/Dependencies.cmake). Це перевірені версії для цієї збірки. Окремий проєкт foclassic зберігає старий спосіб підключення бібліотек.

## Підготовка

Оригінальний [SDK AngelScript 2.39.0](../third_party/sources/angelscript-2.39.0.zip) зберігається для відтворення локальних змін. Збірка використовує адаптовані вихідні файли з `Source/Engine/AngelScript`. Для перевірки ZIP виконай `Get-FileHash third_party/sources/angelscript-2.39.0.zip` і порівняй результат із SHA-256 нижче.

Архіви `third_party/sources/<пакет>-<тег>.tar.gz` зберігаються як звичайні двійкові файли Git. CMake перевіряє SHA-256 при конфігурації. За відсутності архіву або помилки хешу віднови відповідний файл із перевіреного коміту. Автоматичного звернення до мережі немає. Ліцензії та код розпаковуються в `build/<конфігурація>/_deps/<пакет>-src`. [Перевірка ризиків і порядок оновлення](DEPENDENCY-SECURITY.md).

| Пакет | Версія | Використання |
| --- | --- | --- |
| fltk | 1.3.11 | Вікна, OpenGL і таблиця регістру символів. Заміна 1.3.2 |
| libjpeg-turbo | 3.1.3 | Статичний JPEG без SIMD, NASM не потрібен |
| libpng | 1.6.59 | PNG для клієнта, Mapper і серверних скриптів. Заміна 1.5.6 |
| zlib | 1.3.2 | Стиснення без API gzFile. Заміна 1.2.5. Файли MiniZip залишаються з FOClassic |
| devil | 1.8.0 | Завантаження зображень. Заміна 1.7.8. Вимкнені GIF, EXR, JP2, LCMS, MNG, TIF, WDP |
| portaudio | 19.7.0 | Звуковий пристрій клієнта |
| ogg | 1.3.6 | Контейнер Ogg |
| vorbis | 1.3.7 | Декодування звуку, vorbisfile з локальними перевірками меж |
| theora | 1.2.0 | Декодер відео без асемблерних оптимізацій |
| pthreads | 2.9.1 | pthreads-win32, статична збірка замість pthreadVC2 2.8.0 |

FLTK і libjpeg-turbo збираються як окремі Release-проєкти для всіх конфігурацій. У розпакованому FLTK CMake прибирає дублікати rint і copysign, які вже визначає MSVC. Решта бібліотек збираються разом з основними цілями. Для поширення збірок слід перевірити ліцензійні файли кожного пакета, зокрема COPYING і COPYING.LIB у pthreads.

## Компоненти, що залишилися

- [AngelScript 2.39.0](https://www.angelcode.com/angelscript/sdk/files/angelscript_2.39.0.zip), препроцесор 0.7, GLEW 2.3.1, ACM і SHA-2 компілюються з локального коду.
- SHA-256 архіву SDK `F029BEA4E52C360C750D3A805B80F9317D177241FADBC8F93845E38355D11287`. Ядро й публічний заголовок взято з `sdk/angelscript`. Збережено власні доповнення FOClassic у `AngelScript/Addons`. Під час наступного оновлення перевір локальний шлях заголовка в `as_config.h` і три правки з позначкою SPP у `as_compiler.cpp`. Вони забезпечують копіювання літерала для змінюваного `string&`, підтримку обох форм `array.length` і `array.length()` та звільнення тимчасових аргументів після ініціалізації глобальної змінної або поля класу. Ці випадки перевіряє [AngelScriptCompatibility.fos](../tests/AngelScriptCompatibility.fos).
- Динамічні розширення з Source/Extensions у збірці SPP використовують заголовок FOClassic та AngelScript із каталогу Headers, створеного під час конфігурації рушія. Стара копія заголовка залишається для окремих проєктів Visual Studio. Для Win32 перевіряється розмір std::string у 24 байти. Сумісність не гарантується при змішуванні різних збірок EXE та DLL.
- ClientGL і MapperGL використовують лише OpenGL, GLEW і GLU. Шейдери GLSL постачаються в `Content/assets/base.zip`. Версія з Direct3D 9 залишилась у [архівній збірці Win32](../BUILD-x86.md).
- Assimp 6.0.6 збирається зі скороченого архіву SPP для x64. Тест ClientMediaX64 перевіряє імпорт моделі X.

## Збірка рушія

Єдина точка входу — [кореневий CMakeLists.txt](../CMakeLists.txt) SPP для Windows x64. Він підключає FOClassic як рушій та Source/Extensions як набір ігрових розширень. [Dependencies.cmake](../cmake/Dependencies.cmake) перевіряє SHA-256 локальних архівів. Збірка без мережі підтримується.

У [Source/Engine/Libs](../Source/Engine/Libs) залишилися ACM, препроцесор AngelScript, SHA-2 і файли MiniZip для читання ZIP через актуальну zlib.

Після припинення окремої збірки FOClassic вилучено старі копії Assimp, GLEW, zlib і всі десять каталогів `.bin`.

| Вилучені каталоги | Що використовує SPP |
| --- | --- |
| `distorm.bin`, `event2.bin` | diStorm більше не використовується, event2 був потрібен лише для Unix |
| `pthread.bin` | pthreads-win32 з локального архіву |
| `fltk.bin`, `il.bin`, `jpeg.bin`, `png.bin` | FLTK, DevIL, libjpeg-turbo та libpng з локальних архівів |
| `ogg.bin`, `theora.bin`, `portaudio.bin` | Ogg, Theora та PortAudio з локальних архівів |

## Перехід на x64

1. [Інструменти x64](../BUILD-x64.md) збирають Server, ClientGL, MapperGL, ASCompiler, Shared та вісім розширень. Check-x64.bat перевіряє виклик нативної функції з AngelScript і компіляцію трьох груп скриптів. Для окремої перевірки всіх бібліотек є ціль x64-probe.
2. Сервер Win64 використовує лічильники пам’яті Windows. Перевірки ABI у tests/ServerABI64.h компілюються разом із сервером та Utils64.dll.
3. Перевірити різні типи моделей, аудіо, відео й зображень.
4. Перед оновленням готових бінарних файлів окремо перевірити довгу сесію, відтворення відео, перенесення збережень і діагностику пам'яті.

## Перевірка після оновлення

Виконати Build.bat для Release, Debug та RelWithDebInfo. Потім Deploy.bat Release і Check-Scripts.bat. Перевірити вхід до існуючого світу і завантаження карти в ClientGL, відкриття та збереження карти в MapperGL. Інструкції є в [BUILD-x64.md](../BUILD-x64.md).

Після змін у check_trap_look перевірити видимість пасток у грі на відкритому місці та за стіною.
