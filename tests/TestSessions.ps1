param([ValidateRange(1024,65535)][int]$Port = 36568)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$dest = "$root\build\local-session-$([guid]::NewGuid())"
Write-Output "Test installation $dest"
if ([Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveTcpListeners().Port -contains $Port) {
    throw "Port $Port unavailable"
}
foreach ($role in 'Client','Server') {
    & "$root\cmake\StageGame.ps1" -Profile $role -Dest "$dest\$role" -LibDir "$root\build\x64\Source\Extensions" -Port $Port
}
$bin = "$root\build\x64\Source\Engine"
Copy-Item "$bin\Server.exe" "$dest\Server"
Copy-Item "$bin\ClientGL.exe" "$dest\Client\EngineProbe.exe"
Copy-Item "$bin\SessionManager.exe" $dest
& "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /platform:x64 /codepage:65001 /main:SessionX64 /reference:System.Web.Extensions.dll "/out:$dest\SessionX64.exe" "$PSScriptRoot\SessionX64.cs" "$root\Tools\SessionManager\Session.cs" "$root\Tools\SessionManager\Menu.cs"
if ($LASTEXITCODE) { throw 'Session harness compilation failed' }
Copy-Item "$dest\SessionX64.exe" "$dest\Client\ClientGL.exe"
Push-Location $dest
try {
    & "$dest\SessionX64.exe" $Port
    if ($LASTEXITCODE) { throw 'Session harness failed' }
    if ((Get-Content Client\launch.txt -Raw) -ne "--SkipIntro --RemoteHost 127.0.0.1 --ProxyType 0 --RemotePort $Port") {
        throw 'Wrong local endpoint'
    }
    if (!(Select-String -Path Client\clientlogs\*.log -SimpleMatch 'Graphics smoke presented 240 frames' -Quiet)) {
        throw 'Missing rendered frames'
    }
    Write-Output 'Session checks passed.'
}
finally { Pop-Location }
