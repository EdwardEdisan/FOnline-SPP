# Перевірка залежностей SPP від 23.12.2026

Перевірено 11 пакетів із [маніфесту](../cmake/Dependencies.cmake) за публічними повідомленнями OSV, [Debian Security Tracker](https://security-tracker.debian.org/tracker/) та розробників. Зіставлено версії й склад цілей SPP. Перевірка відомих проблем не гарантує відсутності невідомих вразливостей або шкідливого коду.

| Пакет | Результат для кореневої збірки SPP |
| --- | --- |
| libpng | Оновлено 1.6.55 до [1.6.59](https://libpng.org/pub/png/libpng.html). Виправлення включають [CVE-2026-33416](https://github.com/pnggroup/libpng/security/advisories/GHSA-m4pc-p4q3-4c7j) та [CVE-2026-46675](https://github.com/pnggroup/libpng/security/advisories/GHSA-qvg3-h654-xq3j). Утиліти pngimage і pnm2png не збираються. |
| DevIL 1.8.0 | [CVE-2017-20286](https://osv.dev/vulnerability/CVE-2017-20286) стосується GIF. Встановлено IL_NO_GIF. Ресурси GIF через DevIL більше не підтримуються. |
| Vorbis 1.3.7 | Локальні зміни у vorbisfile.c для [CVE-2026-137078](https://osv.dev/vulnerability/CVE-2026-137078) та [CVE-2026-137079](https://osv.dev/vulnerability/CVE-2026-137079). Додано перевірку індексу в ov_time_tell, обробку непозитивної кількості семплів і правильний розмір заповнення нулями в _ov_getlap. SoundManager не викликає ці API напряму. Запобіжники потребують окремої регресійної перевірки. |
| zlib 1.3.2 | [CVE-2026-85091](https://osv.dev/vulnerability/CVE-2026-85091) стосується запису gzip. Вилучено gzFile API. Залишено стиснення в пам’яті та MiniZip FOClassic. |
| FLTK 1.3.11 | [CVE-2026-135433](https://osv.dev/vulnerability/CVE-2026-135433), [116723](https://security-tracker.debian.org/tracker/CVE-2026-116723), [116724](https://security-tracker.debian.org/tracker/CVE-2026-116724) стосуються Fl_BMP_Image. Збираємо fltk і fltk_gl без fltk_images. Перед підключенням fltk_images потрібна повторна перевірка. |
| Theora 1.2.0 | [CVE-2026-5673](https://security-tracker.debian.org/tracker/CVE-2026-5673) стосується обробника AVI. Включено лише декодер Theora. |
| libjpeg-turbo 3.1.3 | [CVE-2026-75466](https://security-tracker.debian.org/tracker/CVE-2026-75466) описує PNG-завантажувач 3.2.0. Використовується jpeg-static 3.1.3 без утиліт. |
| Ogg 1.3.6, PortAudio 19.7.0, diStorm 3.5.2, pthreads-win32 2.9.1 | Підтверджених збігів саме для цих версій у переглянутих повідомленнях не встановлено. Покриття базами неповне. |

Вихідні архіви збережені без змін. Сканер за номером версії може показувати попередження для відключених компонентів та локальних виправлень. Автономна збірка foclassic, старі .bin, AngelScript, GLEW, інші локальні джерела, SDK та ігрові дані не входять до цієї перевірки.

## Ручне оновлення

1. Узгодь зміну версії та перевір повідомлення безпеки й ліцензію. Для GitHub джерело задають repo і ref у spp_source, адреса архіву має формат `https://codeload.github.com/<repo>/tar.gz/refs/tags/<ref>`. Для [pthreads](https://sourceware.org/pub/pthreads-win32/) це pthreads-w32-2-9-1-release.tar.gz.
2. Завантаж файл вручну. Перевір підпис або опубліковану контрольну суму за наявності. Для нинішніх файлів SHA-256 обчислено локально, незалежної перевірки підписів не проведено.
3. Поклади архів у third_party/sources, онови тег і SHA-256 у cmake/Dependencies.cmake. Переглянь локальні зміни FLTK, DevIL, zlib і Vorbis. Збери в чистій папці, перевір скрипти й запуск. Включи архів, маніфест і документацію до одного коміту.
4. Під час розповсюдження враховуй ліцензії пакетів у вихідних архівах.

Старі сценарії SelfUpdate.cmake вимагають явного дозволу на завантаження. Системні пакети старих Linux CI та Git LFS для ігрових даних є окремими механізмами.
