# Builds the game and writes dist\DragonQuestV.exe, with every resource packed
# inside: the game's data (assets) and the PC version's additions (addons,
# when there are some). When assets is incomplete, its data is extracted first
# from the files in ROMandOBBfileHere: the European DS ROM (.nds, or a .zip
# holding it) and the Android version's data files (.obb, optional: HD sound;
# without them, or when they hold no sounds, the game keeps the DS sound).
# The game keeps its save, settings and journal in dist\saves.
$ErrorActionPreference = 'Stop'

# Visual Studio 2022 with its C++ tools, found by the Visual Studio installer's own tool.
function Find-VisualStudio {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (-not (Test-Path $vswhere)) { return $null }
    $path = & $vswhere -latest -products * -version '[17.0,18.0)' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if ($path) { return ($path | Select-Object -First 1) }
    return $null
}

# CMake: on the PATH, installed on its own, or the one Visual Studio comes with.
function Find-CMake($visualStudio) {
    $found = Get-Command cmake -ErrorAction SilentlyContinue
    if ($found) { return $found.Source }
    $candidates = @((Join-Path $env:ProgramFiles 'CMake\bin\cmake.exe'))
    if ($visualStudio) { $candidates += Join-Path $visualStudio 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' }
    foreach ($candidate in $candidates) { if (Test-Path $candidate) { return $candidate } }
    return $null
}

# Started from Explorer (double-click, "Run with PowerShell"): the window stays
# open at the end, so its messages can be read.
function Test-StartedFromExplorer {
    try {
        $parent = (Get-CimInstance Win32_Process -Filter "ProcessId=$PID").ParentProcessId
        $name = (Get-Process -Id $parent -ErrorAction Stop).ProcessName
        return $name -eq 'explorer'
    } catch { return $false }
}

$failed = $false
Push-Location $PSScriptRoot
try {
    $visualStudio = Find-VisualStudio
    if (-not $visualStudio) {
        throw 'Visual Studio 2022 with "Desktop development with C++" was not found. Install it (or add that workload in the Visual Studio Installer), then build again.'
    }
    $cmake = Find-CMake $visualStudio
    if (-not $cmake) { throw 'CMake was not found. Install CMake 3.24 or later (cmake.org), or the "C++ CMake tools for Windows" component of Visual Studio.' }
    Write-Host "Visual Studio: $visualStudio"
    Write-Host "CMake: $cmake"

    & $cmake --preset windows-game
    if ($LASTEXITCODE -ne 0) { throw 'Configuration failed (see the messages above)' }
    & $cmake --build --preset windows-game --parallel 8
    if ($LASTEXITCODE -ne 0) { throw 'Build failed (see the messages above)' }
    $pack = '.\build32\Release\dqv_pack.exe'
    $inbox = 'ROMandOBBfileHere'

    # The game's data, from the player's ROM.
    if (-not (Test-Path 'assets\data\SOUND\sound_data.sdat')) {
        $rom = Get-ChildItem $inbox -Filter *.nds -File -ErrorAction SilentlyContinue | Select-Object -First 1
        if (-not $rom) {
            $zip = Get-ChildItem $inbox -Filter *.zip -File -ErrorAction SilentlyContinue | Select-Object -First 1
            if ($zip) {
                $unzipped = 'build32\rom'
                if (Test-Path $unzipped) { Remove-Item -Recurse -Force $unzipped }
                Expand-Archive -LiteralPath $zip.FullName -DestinationPath $unzipped
                $rom = Get-ChildItem $unzipped -Filter *.nds -File -Recurse | Select-Object -First 1
                if (-not $rom) { throw "$($zip.Name) contains no .nds ROM" }
            }
        }
        if (-not $rom) { throw "Put your European Dragon Quest V ROM (.nds, or a .zip holding it) in the $inbox folder, then build again." }
        Write-Host "Extracting the game's data from $($rom.Name)"
        & $pack --rom $rom.FullName assets
        if ($LASTEXITCODE -ne 0) { throw 'ROM extraction failed' }
        if ($unzipped) { Remove-Item -Recurse -Force $unzipped }
    }

    # HD sound, from the Android version's data files (optional): main.*.obb,
    # then patch.*.obb, whose files replace those of the main one.
    $mobile = 'assets\data\SOUND\MOBILE'
    if (-not (Get-ChildItem $mobile -Filter *.akb -File -Recurse -ErrorAction SilentlyContinue | Select-Object -First 1)) {
        $obbs = @(Get-ChildItem $inbox -Filter *.obb -File -ErrorAction SilentlyContinue | Sort-Object { if ($_.Name -like 'patch.*') { 1 } else { 0 } }, Name)
        $found = $false
        foreach ($obb in $obbs) {
            Write-Host "Extracting the HD sound from $($obb.Name)"
            & $pack --obb $obb.FullName assets
            if ($LASTEXITCODE -eq 0) { $found = $true }
            else { Write-Warning "$($obb.Name) gave no sounds (see above)." }
        }
        if (-not $found) {
            if (Test-Path $mobile) { Remove-Item -Recurse -Force $mobile }
            if ($obbs.Count -eq 0) { Write-Warning "No .obb file in $inbox`: the game will use the DS sound." }
            else { Write-Warning 'No HD sound found in the .obb files: the game will use the DS sound.' }
        }
    }

    New-Item -ItemType Directory -Force dist | Out-Null
    $folders = @('assets')
    if (Test-Path 'addons') { $folders += 'addons' }
    if (Test-Path 'dist\DragonQuestV.exe.packing') { Remove-Item -Force 'dist\DragonQuestV.exe.packing' }
    & $pack build32\Release\DragonQuestV.exe @folders dist\DragonQuestV.exe
    if ($LASTEXITCODE -ne 0) { throw 'Packaging failed' }
    # The installer to share: the engine alone, without any game data.
    Copy-Item build32\Release\DQV-PC-Setup.exe dist\DQV-PC-Setup.exe -Force
    Write-Host 'Created dist\DragonQuestV.exe and dist\DQV-PC-Setup.exe' -ForegroundColor Green
} catch {
    $failed = $true
    Write-Host ''
    Write-Host "ERROR: $($_.Exception.Message)" -ForegroundColor Red
} finally {
    Pop-Location
}
if (Test-StartedFromExplorer) { Read-Host 'Press Enter to close' | Out-Null }
if ($failed) { exit 1 }
