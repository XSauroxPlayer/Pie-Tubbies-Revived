# Builds dist\Pie-Tubbies-Revived.zip: the original game, our DLL, default settings and the readme, with 7-Zip.
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$sevenZip = "$env:ProgramFiles\7-Zip\7z.exe"
if (-not (Test-Path $sevenZip)) { throw '7-Zip not found' }

& "$root\build.bat"
if ($LASTEXITCODE) { throw 'build failed' }

# A fresh folder: no settings or scores of whoever builds it.
$stage = "$root\dist\Pie-Tubbies-Revived"
if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
python "$root\tools\build.py" $stage
if ($LASTEXITCODE) { throw 'build.py failed' }
Copy-Item "$root\docs\README-Revived.txt" $stage
foreach ($name in 'Pie Tubbies.exe', 'cncs232.dll', 'Tubbies.html', 'winmm.dll', 'PieTubbies.ini', 'README-Revived.txt') {
    if (-not (Test-Path "$stage\$name")) { throw "missing: $name" }
}

$zip = "$stage.zip"
if (Test-Path $zip) { Remove-Item $zip }
Push-Location "$root\dist"
& $sevenZip a -tzip -mx=9 $zip 'Pie-Tubbies-Revived' | Out-Null
$failed = $LASTEXITCODE
Pop-Location
if ($failed) { throw '7-Zip failed' }
"$zip  $((Get-Item $zip).Length) bytes  SHA-256 $((Get-FileHash $zip -Algorithm SHA256).Hash)"
