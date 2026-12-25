# Set FEV 1.6's two working directories relative to its own launcher.
param([Parameter(Mandatory=$true)][string]$Jar)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
Add-Type -AssemblyName System.IO.Compression
$enc=[Text.Encoding]::GetEncoding(28591)
$zip=[IO.Compression.ZipFile]::Open((Resolve-Path $Jar),'Update')
try {
    $entry=$zip.GetEntry('net/fodev/tools/frm/view/MainFrame.class')
    $stream=$entry.Open()
    try {
        $buffer=[IO.MemoryStream]::new()
        $stream.CopyTo($buffer)
        $data=$enc.GetString($buffer.ToArray())
        foreach($pair in @(@('e:/Coding/FOnline/Extracts/fallout.dat/art/critters','.'),@('e:/Coding/FOnline/Exports','Exports'))){
            $old=$pair[0]
            $new=$pair[1]
            $prefix=[string][char]1+[char]0
            $token=$prefix+[char]$old.Length+$old
            if(!$data.Contains($token)){throw "Unexpected FEV version: $old"}
            $data=$data.Replace($token,($prefix+[char]$new.Length+$new))
        }
        $bytes=$enc.GetBytes($data)
        $stream.SetLength(0)
        $stream.Position=0
        $stream.Write($bytes,0,$bytes.Length)
    } finally { $stream.Dispose() }
} finally { $zip.Dispose() }
