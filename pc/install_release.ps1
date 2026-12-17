# Extract the whole release first. Run .\Install.ps1 -WhatIf to preview.
# For a portable installation use .\Install.ps1 -VodkaDir 'D:\VODKA'.
[CmdletBinding(SupportsShouldProcess)]
param(
    [Alias('VodkaRoot')]
    [ValidateNotNullOrEmpty()]
    [string]$VodkaDir = (Join-Path $env:LOCALAPPDATA 'VODKA')
)

$ErrorActionPreference = 'Stop'
# Keep the script ASCII for Windows PowerShell 5.1.
$displayName = "Digamma"
# Shared renderer builds from previous emulator, music and video releases.
# A different local build could be newer or customized. Leave it untouched.
$previousRenderers = @(
    '7C23485475E8C70D4EBE727BA48FC259C10638DE776A3ADD90A61E0425BAB376' # Digamma 0.5.1
    '69DC9A9A0E18F435F376179AB703539023C3C363A1B929EC3407F4453EC90E85' # Digamma 0.5.2
    '4B90796CB3AFC701213F0E970C5452F4DDF9D0317978EF938489AC0746065D34' # Digamma 0.5.3
    'D462EB5F202576023D16554C87191F7ED6CC879C27BB29A8D6ED87E0C6DEC206' # Spotify 0.1.0
    '8241BE8308426DCD4E9F5FD6971E23B3BF2AEF6A0FBA8549E0B8ABD04B8A2FF3' # Theme update
    '2FF1B9B919A858A04EAF9794D8B5C2BAD079367D19C9C2DE772996894F6046FE' # Plex Video
    '949A826DE8617FB2A6CD49C5239FBC9BD882511A442BD8C06C1FE30550F293C3' # Plex 0.1.1
    '1DE10854B435C068F155E8331CC889FFA641CF524F29D2E153AF752A94F43EBB' # Digamma 0.5.4, Spotify 0.1.1, Plex 0.1.2
    '1395C2EC1B0BC668BAE4DE251D7270E8DDE19C1F2AD7AFA4FD263B3424FBCE24' # Sixify 0.1.2, Netsix 0.1.3
    '48BEF789136D26E2EA6ADD494A4087B13887532FF727B0A145BF384D5964315A' # Direct launch preview
    'F2E3E6EAC4FB7BF1E8CB272F134A6DB72C5FC9BDBD9953A33874E8501EDDBFCF' # GameShark preview
)

function Get-DigammaDigest([string]$Path) {
    $hash = [Security.Cryptography.SHA256]::Create()
    try {
        $stream = [IO.File]::OpenRead($Path)
        try { [BitConverter]::ToString($hash.ComputeHash($stream)).Replace('-', '') }
        finally { $stream.Dispose() }
    } finally { $hash.Dispose() }
}

function Test-DigammaPath([string]$Path, [bool]$Directory) {
    if (!(Test-Path -LiteralPath $Path)) { return $false }
    $item = Get-Item -LiteralPath $Path -Force
    if ($item.PSProvider.Name -ne 'FileSystem' -or $item.PSIsContainer -ne $Directory -or
        ($item.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        throw "Unexpected file type or link at $Path. Check the folder before installing."
    }
    return $true
}

if (!(Test-DigammaPath $VodkaDir $true) -or
    !(Test-DigammaPath (Join-Path $VodkaDir 'vodka.exe') $false)) {
    throw "Could not find vodka.exe in $VodkaDir. Use -VodkaDir with the folder containing vodka.exe."
}
$root = (Get-Item -LiteralPath $VodkaDir).FullName
if ($root -eq $PSScriptRoot -or $PSScriptRoot.StartsWith(
        $root.TrimEnd('\') + '\', [StringComparison]::OrdinalIgnoreCase)) {
    throw 'Extract the ZIP to a separate folder outside VODKA and run Install.ps1 there.'
}
if (Get-Process -Name 'vodka','larp','game_scarlett_master','GTAVI','GTA6','Digamma' -ErrorAction SilentlyContinue) {
    throw "Close VODKA and the game before installing $displayName."
}


foreach ($legacy in 'Spotify.dll','Plexify.dll','Digamma.asi','larp_phone_web.dll','tekila-phone-apps.dll','tekila_phone_apps.dll') {
    if (Test-Path -LiteralPath (Join-Path $root "mods\$legacy")) {
        throw "Move the older phone renderer mods\$legacy outside mods before installing Digamma."
    }
}

# The release manifest contains only runtime files, never a user's data.
$folders = @('mods', 'mods\Digamma', 'mods\Digamma\roms', 'mods\Digamma\cores', 'mods\Digamma\saves', 'mods\Digamma\system')
foreach ($system in 'GB','GBC','GBA','NES','SNES','Genesis') { $folders += "mods\Digamma\roms\$system" }
$manifest = Join-Path $PSScriptRoot 'Digamma-files.sha256'
$package = @{}
foreach ($line in [IO.File]::ReadAllLines($manifest)) {
    if ($line -notmatch '^([0-9a-f]{64})  (mods/Digamma(?:\.dll|/(?:Player\.dll|Digamma\.exe|README\.md|LICENSE|NOTICE\.txt|fetch_cores\.py|cores/[a-z0-9_]+_libretro\.dll|skins/[^/]+\.png|licenses/.+)))$') {
        throw "Unexpected release entry. Extract the entire ZIP again."
    }
    $digest = $Matches[1]
    $file = $Matches[2]
    if ($file -match '[\\:*?"<>|]|(^|/)\.|[. ](/|$)|//') { throw "Invalid release path." }
    $name = $file.Replace('/','\')
    if ($package.ContainsKey($name)) { throw "Duplicate release entry." }
    $package[$name] = $digest
    $parent = [IO.Path]::GetDirectoryName($name)
    while ($parent -and $parent -notin $folders) {
        $folders += $parent
        $parent = [IO.Path]::GetDirectoryName($parent)
    }
}
foreach ($required in 'mods\Digamma.dll','mods\Digamma\Player.dll','mods\Digamma\Digamma.exe') {
    if (!$package.ContainsKey($required)) { throw "Missing $required in release manifest." }
}
$missing = @()
foreach ($folder in ($folders | Sort-Object Length)) {
    $destination = Join-Path $root $folder
    if (!(Test-DigammaPath $destination $true)) { $missing += $destination }
}

$backup = Join-Path $root ('Digamma-backup-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
if (Test-Path -LiteralPath $backup) { throw "Backup already exists at $backup. Try again." }
$changes = @()
foreach ($name in $package.Keys) {
    $source = Join-Path $PSScriptRoot $name
    $target = Join-Path $root $name
    if (!(Test-DigammaPath $source $false) -or (Get-DigammaDigest $source) -ne $package[$name]) {
        throw "Missing or changed release file $name. Extract the entire ZIP again."
    }
    $exists = Test-DigammaPath $target $false
    if ($exists) {
        $before = Get-DigammaDigest $target
        if ($before -eq $package[$name]) { continue }
        if ($name -like 'mods\Digamma\skins\*') { Write-Output "Keeping custom skin $name."; continue }
        if ($name -eq 'mods\Digamma.dll' -and $before -notin $previousRenderers) {
            throw "Unrecognized shared renderer at $target. No files changed. Check for a newer release or move this DLL outside mods before retrying."
        }
    }
    $changes += [pscustomobject]@{
        Name = $name; Source = $source; Target = $target; Exists = $exists
        Original = Join-Path $backup $name
        Stage = Join-Path $backup ("new-" + $changes.Count)
        Saved = $false; Installed = $false
    }
}

if ($changes.Count -or $missing.Count) {
    $previous = @($changes | Where-Object Exists)
    Write-Output "Install $($changes.Count) files and create $($missing.Count) folders."
    if ($previous.Count) { Write-Output "Back up $($previous.Count) previous files to $backup." }
    if (!$PSCmdlet.ShouldProcess($root, 'Install Digamma with the shared phone renderer')) { return }
    $created = @()
    $staged = $false
    try {
        [void](New-Item -ItemType Directory -Path $backup)
        $staged = $true
        foreach ($file in $changes) {
            [IO.File]::Copy($file.Source, $file.Stage, $false)
            if ((Get-DigammaDigest $file.Stage) -ne $package[$file.Name]) { throw "Staging failed for $($file.Name)." }
        }
        foreach ($folder in $missing) {
            [void][IO.Directory]::CreateDirectory($folder)
            $created = @($folder) + $created
        }
        foreach ($file in $previous) {
            [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($file.Original))
            [IO.File]::Move($file.Target, $file.Original)
            $file.Saved = $true
        }
        foreach ($file in $changes) {
            [IO.File]::Move($file.Stage, $file.Target)
            $file.Installed = $true
        }
        if ($previous.Count) {
            $restore = @(
                'Close VODKA and the desktop players.'
                foreach ($file in $changes) { "Move $($file.Target) out of the mods folder." }
                "Copy this backup's mods folder into $root, keeping the same subfolders."
                'Keep your ROMs, saves, states, preferences and firmware in place.'
            )
            Set-Content -LiteralPath (Join-Path $backup 'Restore.txt') -Value $restore -Encoding UTF8
        }
    } catch {
        $cause = $_.Exception.Message
        $incomplete = $false
        foreach ($file in $changes) {
            try {
                if ($file.Installed) { [IO.File]::Move($file.Target, $file.Stage) }
                if ($file.Saved) { [IO.File]::Move($file.Original, $file.Target) }
            } catch {
                $incomplete = $true
                Write-Warning "Could not restore $($file.Target). $($_.Exception.Message)"
            }
        }
        if ($incomplete) { throw "Install failed. $cause Restore remaining originals from $backup\mods." }
        foreach ($folder in $created) {
            try { [IO.Directory]::Delete($folder) } catch { Write-Warning "Kept folder $folder." }
        }
        if ($staged) { Write-Warning "Staging files remain in $backup." }
        throw "Install failed. $cause Previous files are intact."
    }
    if ($previous.Count) { Write-Output "For manual rollback, follow $backup\Restore.txt." }
    else { [IO.Directory]::Delete($backup) } # Empty staging folder only.
}
Write-Output "Digamma is installed. Enable Digamma.dll in VODKA and add your games under $root\mods\Digamma\roms."
