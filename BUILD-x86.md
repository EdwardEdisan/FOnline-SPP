# Win32 — архівна версія

Підтримку Win32 у кореневій збірці SPP припинено. Основні команди описано в [інструкції для x64](BUILD-x64.md). У каталогах Client, Mapper, Server і Server/scripts встановлено x64-версії ClientGL, MapperGL, Server, ASCompiler і восьми розширень. DirectX 9 доступний в архіві. Окремі допоміжні програми без x64-версій, зокрема FOConfig, Updater і DialogEditor, залишено без змін.

Остання версія з профілями x86 та DirectX 9 збережена в коміті `f0d1381` (локальний тег `legacy-win32`). Для роботи з нею створи окремий робочий каталог і користуйся інструкцією в ньому.

```bat
git worktree add --detach ..\SPP-win32 f0d1381
cd ..\SPP-win32
git lfs pull
Build-Deploy.bat Release
```

Збереження Win32 залишаються в попередньому `runtime/Server/save`. Автоматичного перенесення до `runtime/x64/Server/save` немає. Для перевірок використовуй копію світу зі зупиненого сервера.
