@echo off
setlocal
cd /d "%~dp0" || exit /b 1
set "vswhere=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "builder="
for /f "usebackq delims=" %%m in (`"%vswhere%" -latest -products * -requires Microsoft.Component.MSBuild -find MSBuild\Current\Bin\MSBuild.exe`) do set "builder=%%m"
if not defined builder (
    echo Install MSBuild and the .NET Framework 4.8 targeting pack.
    exit /b 1
)
set "src=%CD%\build\tools-x64\projects"
set "out=%CD%\build\tools-x64\bin"
rem Isolate old projects that generate files next to their sources.
for %%p in (CritableEditor DATLib FOCommon FOMonitor ObjectEditor ScriptHost WorldEditor TiledMapper ThirdParty) do (
    robocopy "Tools\%%p" "%src%\%%p" /E /XD bin obj .vs /XF *.exe *.pdb *.user /R:1 /W:1 /NFL /NDL /NJH /NJS /NP
    if errorlevel 8 exit /b 1
)
copy /y "Tools\ToolPaths.props" "%src%\" >nul || exit /b 1
for %%p in (CritableEditor\CritableEditor DATLib\DATLib FOCommon\FOCommon FOMonitor\FOMonitor ScriptHost\ScriptHost ObjectEditor\ObjectEditor WorldEditor\WorldEditor TiledMapper\TiledMapper) do (
    "%builder%" "%src%\%%p.csproj" /nologo /v:minimal /p:Configuration=Release /p:TargetFrameworkVersion=v4.8 /p:PlatformTarget=x64 /p:Prefer32Bit=false "/p:ToolPackageDir=%CD%\PReloaded\Tools" "/p:AppConfig=%CD%\cmake\Tools-x64.config" "/p:OutDir=%out%/" || exit /b 1
)
powershell.exe -NoProfile -Command "$ErrorActionPreference='Stop'; foreach($name in 'CritableEditor.exe','DatLib.dll','FOCommon.dll','FOMonitor.exe','ScriptHost.dll','ObjectEditor.exe','WorldEditor.exe','TiledMapper.exe'){if([Reflection.AssemblyName]::GetAssemblyName((Join-Path $env:out $name)).ProcessorArchitecture -ne 'Amd64'){throw $name}}" || exit /b 1
call Build-Config.bat || exit /b 1
call Tools\Build.bat || exit /b 1
echo Managed x64 tools built in %out%.
exit /b 0
