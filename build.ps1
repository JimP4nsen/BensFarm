# Usage: .\build.ps1 [windows|android|deploy|release|install|tests|editor|run] [-Config debug|release]
#   release: signed release APK in build\, signed with the key in .release\ (not committed; back it up)
# .tools\ is a junction to D:\Projekte\Black-Gold-Tycoon\.tools (Godot, CMake, Ninja, Aseprite are shared).
param(
    [ValidateSet('windows', 'android', 'deploy', 'release', 'install', 'tests', 'editor', 'run')]
    [string]$Action = 'windows',
    [ValidateSet('debug', 'release')]
    [string]$Config = 'debug',
    [string]$InstallDir = 'D:\Projekte\BensFarmInstall'
)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$cmake = "$root\.tools\cmake\bin\cmake.exe"
$ctest = "$root\.tools\cmake\bin\ctest.exe"
$godot = "$root\.tools\godot\Godot_v4.7.2-stable_win64.exe"
$godotConsole = "$root\.tools\godot\Godot_v4.7.2-stable_win64_console.exe"
$adb = 'C:\Android\sdk\platform-tools\adb.exe'
$package = 'org.bensfarm.game'
$releaseKey = "$root\.release"

function Invoke-Checked([string]$Exe, [string[]]$Arguments) {
    & $Exe @Arguments
    if ($LASTEXITCODE) { exit $LASTEXITCODE }
}

function Invoke-Preset([string]$Preset) {
    Invoke-Checked $cmake '--preset', $Preset
    Invoke-Checked $cmake '--build', '--preset', $Preset, '--parallel'
}

function Invoke-AndroidBuild([string]$BuildConfig = $Config) {
    if (-not (Test-Path 'C:\Android\sdk\ndk\27.2.12479018')) { throw 'Android NDK 27.2.12479018 not found in C:\Android\sdk' }
    Invoke-Preset "android-arm64-$BuildConfig"
}

Set-Location $root
switch ($Action) {
    'windows' { Invoke-Preset "windows-$Config" }
    'tests'   {
        Invoke-Preset 'windows-debug'
        Invoke-Checked $ctest '--preset', 'windows-debug'
        # Smoke test: the import refreshes Godot's class cache for new scripts.
        Invoke-Checked $godotConsole '--headless', '--path', "$root\godot", '--import'
        Invoke-Checked $godotConsole '--headless', '--path', "$root\godot", '--script', 'res://tests/smoke_test.gd'
    }
    'android' { Invoke-AndroidBuild }
    'deploy'  {
        if ($Config -ne 'debug') { throw 'deploy supports debug builds only; use the release action for a release APK.' }
        # The Windows library is needed too: the exporting editor loads the extension.
        Invoke-Preset 'windows-debug'
        Invoke-AndroidBuild
        $apk = "$root\build\BensFarm.apk"
        if (Test-Path $apk) { Remove-Item $apk }
        Invoke-Checked $godotConsole '--headless', '--path', "$root\godot", '--export-debug', 'Android', $apk
        if (-not (Test-Path $apk)) { throw 'APK export failed.' }
        Invoke-Checked $adb 'install', '-r', $apk
        Invoke-Checked $adb 'shell', 'input', 'keyevent', 'KEYCODE_WAKEUP'
        Invoke-Checked $adb 'shell', 'am', 'force-stop', $package
        Invoke-Checked $adb 'shell', 'monkey', '-p', $package, '-c', 'android.intent.category.LAUNCHER', '1'
    }
    'release' {
        # Never installed by this script: a release build cannot replace the debug build on a
        # device without uninstalling it, and that deletes the saved games.
        $properties = "$releaseKey\release.properties"
        if (-not (Test-Path $properties)) { throw "Release key not found: $properties" }
        $key = ConvertFrom-StringData (Get-Content $properties -Raw)
        Invoke-Preset 'windows-debug'  # the exporting editor loads the extension
        Invoke-AndroidBuild 'release'
        $apk = "$root\build\BensFarm-release.apk"
        if (Test-Path $apk) { Remove-Item $apk }
        $env:GODOT_ANDROID_KEYSTORE_RELEASE_PATH = "$releaseKey\bensfarm-release.keystore"
        $env:GODOT_ANDROID_KEYSTORE_RELEASE_USER = $key.alias
        $env:GODOT_ANDROID_KEYSTORE_RELEASE_PASSWORD = $key.password
        try {
            Invoke-Checked $godotConsole '--headless', '--path', "$root\godot", '--export-release', 'Android', $apk
        } finally {
            Remove-Item Env:GODOT_ANDROID_KEYSTORE_RELEASE_PASSWORD
        }
        if (-not (Test-Path $apk)) { throw 'APK export failed.' }
        "Release APK: $apk"
    }
    'install' {
        # Self-contained Windows release (exe, pck, extension dll) in $InstallDir; copy that folder to another PC.
        # Library only (target bensfarm): the unit tests are not needed here.
        foreach ($preset in 'windows-debug', 'windows-release') {  # debug: the exporting editor loads it; release: the exported game
            Invoke-Checked $cmake '--preset', $preset
            Invoke-Checked $cmake '--build', '--preset', $preset, '--target', 'bensfarm', '--parallel'
        }
        New-Item -ItemType Directory -Force $InstallDir | Out-Null
        Get-ChildItem $InstallDir -Force | Remove-Item -Recurse -Force
        Invoke-Checked $godotConsole '--headless', '--path', "$root\godot", '--import'
        Invoke-Checked $godotConsole '--headless', '--path', "$root\godot", '--export-release', 'Windows', "$InstallDir\BensFarm.exe"
        if (-not (Test-Path "$InstallDir\BensFarm.exe")) { throw 'Windows export failed.' }
        "Installed to $InstallDir"
    }
    'editor'  { Start-Process $godot -ArgumentList '--editor', '--path', "`"$root\godot`"" }
    'run'     { Start-Process $godot -ArgumentList '--path', "`"$root\godot`"" }
}
