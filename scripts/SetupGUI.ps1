param([switch]$SelfTest, [string]$CaptureDir)

Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
[System.Windows.Forms.Application]::EnableVisualStyles()

$ErrorActionPreference = 'Stop'
$script:ModRoot      = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$script:ModDir       = Join-Path $script:ModRoot 'mod'
$script:ItemDataDir  = Join-Path $script:ModRoot 'itemdata'
$script:BakDir       = Join-Path $script:ModRoot 'backup'
$script:LpDir        = Join-Path $PSScriptRoot 'LevelPoints'

$script:ExpectedExeHash = 'A1EFBBD41EEB8DF08395C4D6511194D416CB70A14054B2A2000B9F5CDBCFA65B'
$script:ExpectedCmlHash = '99C87AF89D1E27ED4FBC881105F4E60111FB2589549CD3097F290A297765A2AD'
$script:AllowedCmlHashes = @(
    '3B0C333BF733D158211C22918FE2DFA9605BAE8EB7FE4F7363BCB6B27E59C71C', # Vanilla CML 7.3
    '99C87AF89D1E27ED4FBC881105F4E60111FB2589549CD3097F290A297765A2AD'  # Silent CML 7.3 (v3.8)
)

# --- Win32 Unicode INI P/Invoke (preserves existing sections & character progress) ---
if (-not ([System.Management.Automation.PSTypeName]'ThaiRpgIni').Type) {
    Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;
using System.Text;
public static class ThaiRpgIni {
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    public static extern uint GetPrivateProfileStringW(
        string lpAppName, string lpKeyName, string lpDefault,
        StringBuilder lpReturnedString, uint nSize, string lpFileName);

    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    [return: MarshalAs(UnmanagedType.Bool)]
    public static extern bool WritePrivateProfileStringW(
        string lpAppName, string lpKeyName, string lpString, string lpFileName);
}
"@
}

function Get-IniValue([string]$iniPath, [string]$section, [string]$key, [string]$defaultVal) {
    if (-not $iniPath -or -not (Test-Path -LiteralPath $iniPath)) { return $defaultVal }
    $full = [System.IO.Path]::GetFullPath($iniPath)
    $sb = New-Object System.Text.StringBuilder 256
    [void][ThaiRpgIni]::GetPrivateProfileStringW($section, $key, $defaultVal, $sb, 256, $full)
    return $sb.ToString()
}

function Set-IniValue([string]$iniPath, [string]$section, [string]$key, [string]$value) {
    $full = [System.IO.Path]::GetFullPath($iniPath)
    $parent = Split-Path -Parent $full
    if ($parent -and -not (Test-Path -LiteralPath $parent)) {
        [System.IO.Directory]::CreateDirectory($parent) | Out-Null
    }
    $ok = [ThaiRpgIni]::WritePrivateProfileStringW($section, $key, $value, $full)
    if (-not $ok) { throw "ไม่สามารถเขียนค่า [$section] $key ลงไฟล์ $full ได้" }
}

function Find-CubeWorldDir {
    $candidates = New-Object System.Collections.Generic.List[string]
    $candidates.Add('C:\Program Files (x86)\Steam\steamapps\common\Cube World')
    $candidates.Add('C:\Program Files\Steam\steamapps\common\Cube World')
    try {
        $reg = Get-ItemProperty -Path 'HKCU:\Software\Valve\Steam' -ErrorAction SilentlyContinue
        if ($reg -and $reg.SteamPath) {
            $steamPath = $reg.SteamPath -replace '/', '\'
            $candidates.Add((Join-Path $steamPath 'steamapps\common\Cube World'))
            $vdf = Join-Path $steamPath 'steamapps\libraryfolders.vdf'
            if (Test-Path -LiteralPath $vdf) {
                $content = Get-Content -Raw -Path $vdf -Encoding UTF8 -ErrorAction SilentlyContinue
                foreach ($m in [regex]::Matches($content, '"path"\s+"([^"]+)"')) {
                    $lib = $m.Groups[1].Value -replace '\\\\', '\'
                    $candidates.Add((Join-Path $lib 'steamapps\common\Cube World'))
                }
            }
        }
    } catch {}
    foreach ($p in ($candidates | Select-Object -Unique)) {
        if (Test-Path -LiteralPath (Join-Path $p 'cubeworld.exe')) { return $p }
    }
    return ''
}

function Get-AvailableFonts([string]$modDir) {
    $list = New-Object System.Collections.Generic.List[object]
    $labelMap = @{
        'ChakraPetch-Bold.ttf'      = 'Chakra Petch Bold (แนะนำ)'
        'Kanit-Bold.ttf'            = 'Kanit Bold (คมชัด อ่านง่าย)'
        'IBMPlexSansThai-Bold.ttf'  = 'IBM Plex Sans Thai Bold (โมเดิร์น)'
        'LeelawadeeUI-Bold.ttf'     = 'Leelawadee UI Bold (สไตล์วินโดวส์)'
        'Leelawadee-Bold.ttf'       = 'Leelawadee Bold (กะทัดรัด)'
        'Tahoma-Bold.ttf'           = 'Tahoma Bold (คลาสสิก)'
    }
    $fontsDir = Join-Path $modDir 'fonts'
    if (Test-Path -LiteralPath $fontsDir) {
        $files = Get-ChildItem -LiteralPath $fontsDir -Filter '*.ttf' -File -ErrorAction SilentlyContinue | Sort-Object Name
        # Put ChakraPetch-Bold first if present
        $ordered = New-Object System.Collections.Generic.List[object]
        foreach ($f in $files) { if ($f.Name -ieq 'ChakraPetch-Bold.ttf') { $ordered.Add($f) } }
        foreach ($f in $files) { if ($f.Name -ine 'ChakraPetch-Bold.ttf') { $ordered.Add($f) } }
        foreach ($f in $ordered) {
            $lbl = if ($labelMap.ContainsKey($f.Name)) { $labelMap[$f.Name] } else { [System.IO.Path]::GetFileNameWithoutExtension($f.Name) }
            $list.Add([PSCustomObject]@{ Label = $lbl; FileName = $f.Name; Path = $f.FullName })
        }
    }
    if ($list.Count -eq 0) {
        $fallback = Join-Path $modDir 'Mods\ThaiMod\font.ttf'
        if (Test-Path -LiteralPath $fallback) {
            $list.Add([PSCustomObject]@{ Label = 'Chakra Petch Bold (ค่าเริ่มต้น)'; FileName = 'font.ttf'; Path = $fallback })
        }
    }
    return $list
}

function Set-ModsSettingsCwb([string]$gameDir, [hashtable]$modStates, [string[]]$removeMods) {
    $cwb = Join-Path $gameDir 'mods-settings.cwb'
    $utf8NoBom = New-Object System.Text.UTF8Encoding($false)
    $existing = New-Object System.Collections.Generic.List[string]
    $handled = @{}

    if (Test-Path -LiteralPath $cwb) {
        Copy-Item -LiteralPath $cwb -Destination ($cwb + '.bak') -Force -ErrorAction SilentlyContinue
        foreach ($raw in [System.IO.File]::ReadAllLines($cwb)) {
            $ln = $raw.Trim()
            if ($ln.Length -eq 0) { continue }
            $normKey = $null
            if ($ln -match '^(Mods[\\/][^:]+):') {
                $normKey = ($Matches[1] -replace '/', '\')
            }
            if ($normKey -and $removeMods -and ($removeMods -contains $normKey)) {
                continue
            }
            if ($normKey -and $modStates.ContainsKey($normKey)) {
                $val = if ($modStates[$normKey]) { '1' } else { '0' }
                $existing.Add("${normKey}:${val}")
                $handled[$normKey] = $true
            } else {
                $existing.Add($ln)
            }
        }
    }

    foreach ($k in $modStates.Keys) {
        if (-not $handled.ContainsKey($k)) {
            $val = if ($modStates[$k]) { '1' } else { '0' }
            $existing.Add("${k}:${val}")
        }
    }

    $content = if ($existing.Count -gt 0) { ($existing -join "`r`n") + "`r`n" } else { '' }
    [System.IO.File]::WriteAllText($cwb, $content, $utf8NoBom)
}

function Update-RetouchDictionary([string]$gameDir, [string]$backupDir, [string]$modDir, [scriptblock]$logFn) {
    $file = Join-Path $gameDir 'Mods\CubeWorldRetouch\dict_en.xml'
    if (-not (Test-Path -LiteralPath $file)) { return }
    $templatePath = Join-Path $modDir 'dict_en.xml'
    if (-not (Test-Path -LiteralPath $templatePath)) { return }

    $original = [System.IO.File]::ReadAllText($file)
    $result = $original
    $template = [System.IO.File]::ReadAllText($templatePath)
    $names = @{
        BrownAlpaca         = 'อัลปากาสีน้ำตาล'
        BlueTurtle          = 'เต่าสีน้ำเงิน'
        BrownCat            = 'แมวสีน้ำตาล'
        WhiteCat            = 'แมวสีขาว'
        GreenSlime          = 'สไลม์สีเขียว'
        PinkSlime           = 'สไลม์สีชมพู'
        YellowSlime         = 'สไลม์สีเหลือง'
        BlueSlime           = 'สไลม์สีน้ำเงิน'
        SkillWaterExplosion = 'ระเบิดวารี'
        SkillFlameTorrent   = 'กระแสเพลิง'
    }
    foreach ($id in $names.Keys) {
        $v = $names[$id]
        if (-not $id.StartsWith('Skill')) { $v = '{ #plural ' + $v + ' | ' + $v + ' }' }
        $pattern = '(<(?:name|speech) id="' + $id + '"[^>]*>\s*)[^<]+?(\s*</)'
        $result = $result -creplace $pattern, ('${1}' + $v + '${2}')
    }
    foreach ($id in 'QuicksandTrap', 'ShadowShooter', 'FlameRush', 'WaterBubbles') {
        foreach ($kind in 'description', 'details') {
            $pattern = '<speech id="' + $kind + ':Skill' + $id + '">[^<]*</speech>'
            $replacement = [regex]::Match($template, $pattern).Value
            if ($replacement) { $result = $result -creplace $pattern, $replacement.Replace('$', '$$') }
        }
    }
    if ($result -ceq $original) { return }
    [xml]$null = $result
    $save = Join-Path $backupDir 'retouch-dict_en.xml'
    if (-not (Test-Path -LiteralPath $save)) { Copy-Item -LiteralPath $file -Destination $save }
    [System.IO.File]::WriteAllText($file, $result, [System.Text.UTF8Encoding]::new($false))
    if ($logFn) { & $logFn 'อัปเดตชื่อและคำอธิบายสกิลใน Retouch แล้ว' }
}

function Get-GameBackupDir([string]$gameDir) {
    return (Join-Path $gameDir 'Mods\ThaiMod_Backup')
}

function Test-IsModdedGameFile([string]$filePath, [string]$fileName) {
    if (-not (Test-Path -LiteralPath $filePath -PathType Leaf)) { return $false }
    try {
        if ($fileName -ieq 'dict_en.xml') {
            $modDict = Join-Path $script:ModDir 'dict_en.xml'
            if ((Test-Path -LiteralPath $modDict) -and ((Get-FileHash -LiteralPath $filePath -Algorithm SHA256).Hash -eq (Get-FileHash -LiteralPath $modDict -Algorithm SHA256).Hash)) {
                return $true
            }
            $sample = [System.IO.File]::ReadAllText($filePath, [System.Text.Encoding]::UTF8)
            return ($sample -match '[\u0E00-\u0E7F]')
        }
        if ($fileName -ieq 'resource1.dat' -or $fileName -ieq 'resource2.dat') {
            $h = (Get-FileHash -LiteralPath $filePath -Algorithm SHA256).Hash
            $modFonts = @()
            $fontsDir = Join-Path $script:ModDir 'fonts'
            if (Test-Path -LiteralPath $fontsDir) { $modFonts += @(Get-ChildItem -LiteralPath $fontsDir -Filter '*.ttf' -File | Select-Object -ExpandProperty FullName) }
            foreach ($extra in @((Join-Path $script:ModDir 'Mods\ThaiMod\font.ttf'), (Join-Path $script:ModDir 'resource1.dat'))) {
                if (Test-Path -LiteralPath $extra) { $modFonts += $extra }
            }
            foreach ($mf in ($modFonts | Select-Object -Unique)) {
                if ((Get-FileHash -LiteralPath $mf -Algorithm SHA256).Hash -eq $h) { return $true }
            }
            return $false
        }
        if ($fileName -ieq 'logo.bmp') {
            $modLogo = Join-Path $script:ModDir 'logo.bmp'
            if (Test-Path -LiteralPath $modLogo) {
                return ((Get-FileHash -LiteralPath $filePath -Algorithm SHA256).Hash -eq (Get-FileHash -LiteralPath $modLogo -Algorithm SHA256).Hash)
            }
        }
    } catch {}
    return $false
}

function Install-BackupOriginals([string]$gameDir, [scriptblock]$logFn = $null) {
    $gameBak = Get-GameBackupDir $gameDir
    if (-not (Test-Path -LiteralPath $gameBak)) {
        New-Item -ItemType Directory -Force -Path $gameBak | Out-Null
    }
    foreach ($bf in @('dict_en.xml', 'resource1.dat', 'resource2.dat', 'logo.bmp')) {
        $dst = Join-Path $gameBak $bf
        if (Test-Path -LiteralPath $dst) { continue }
        $legacy = Join-Path $script:BakDir $bf
        if ((Test-Path -LiteralPath $legacy) -and (-not (Test-IsModdedGameFile $legacy $bf))) {
            Copy-Item -LiteralPath $legacy -Destination $dst -Force
            if ($logFn) { & $logFn "ย้ายไฟล์สำรองต้นฉบับไปเก็บใน Mods\ThaiMod_Backup\: $bf" }
            continue
        }
        $src = Join-Path $gameDir $bf
        if (Test-Path -LiteralPath $src) {
            if (Test-IsModdedGameFile $src $bf) {
                if ($logFn) { & $logFn "ข้ามการสำรอง $bf (ตรวจพบว่าเป็นไฟล์ม็อดอยู่แล้ว)" }
                continue
            }
            Copy-Item -LiteralPath $src -Destination $dst -Force
            if ($logFn) { & $logFn "สำรองไฟล์ต้นฉบับ: $bf" }
        }
    }
}

# --- World Manager Helpers (Save\ThaiRPG_Worlds\worlds.json + <id>.db) ---
function Get-WorldsDir([string]$gameDir) {
    return (Join-Path $gameDir 'Save\ThaiRPG_Worlds')
}

function Get-WorldsRegistryPath([string]$gameDir) {
    return (Join-Path (Get-WorldsDir $gameDir) 'worlds.json')
}

function Apply-WorldProfileToIni([string]$gameDir, $prof) {
    $ini = Join-Path $gameDir 'Mods\LevelPoints.ini'
    $vEn = if ($prof.enableWorldGen) { '1' } else { '0' }
    $vNo = if ($prof.noOcean) { '1' } else { '0' }
    $vSp = if ($prof.unrestrictedSpawn) { '1' } else { '0' }
    $vAu = if ($prof.autoRandomSeed) { '1' } else { '0' }
    Set-IniValue $ini 'WorldGen' 'EnableWorldGen'    $vEn
    Set-IniValue $ini 'WorldGen' 'NoOcean'           $vNo
    Set-IniValue $ini 'WorldGen' 'UnrestrictedSpawn' $vSp
    Set-IniValue $ini 'WorldGen' 'BiomeMode'         ([string][int]$prof.biomeMode)
    Set-IniValue $ini 'WorldGen' 'TerrainScalePct'   ([string][int]$prof.terrainScalePct)
    Set-IniValue $ini 'WorldGen' 'ExtraMobSpawns'    ([string][int]$prof.extraMobSpawns)
    Set-IniValue $ini 'WorldGen' 'WorldSeed'         ([string][int]$prof.seed)
    Set-IniValue $ini 'WorldGen' 'AutoRandomSeed'    $vAu
}

function Save-WorldRegistry([string]$gameDir, $reg) {
    $wDir = Get-WorldsDir $gameDir
    if (-not (Test-Path -LiteralPath $wDir)) { New-Item -ItemType Directory -Force -Path $wDir | Out-Null }
    $json = $reg | ConvertTo-Json -Depth 6
    [System.IO.File]::WriteAllText((Get-WorldsRegistryPath $gameDir), $json, [System.Text.UTF8Encoding]::new($false))
}

function Get-WorldDbPath([string]$gameDir, [string]$worldId, [bool]$live = $false) {
    if ($live) { return (Join-Path $gameDir 'Save\world.db') }
    return (Join-Path (Get-WorldsDir $gameDir) ($worldId + '.db'))
}

function Load-WorldRegistry([string]$gameDir) {
    $saveDir = Join-Path $gameDir 'Save'
    $liveDb  = Join-Path $saveDir 'world.db'
    $legDef  = Join-Path (Get-WorldsDir $gameDir) 'world_default.db'
    $regPath = Get-WorldsRegistryPath $gameDir
    if (Test-Path -LiteralPath $regPath) {
        try {
            $raw = [System.IO.File]::ReadAllText($regPath, [System.Text.Encoding]::UTF8)
            $obj = $raw | ConvertFrom-Json
            $arr = New-Object System.Collections.ArrayList
            $maxCell = 0
            foreach ($w in @($obj.worlds)) {
                if ($w) {
                    $cid = 0
                    if ($w.PSObject.Properties['cellId']) { $cid = [int]$w.cellId }
                    if ($cid -gt $maxCell) { $maxCell = $cid }
                    [void]$arr.Add($w)
                }
            }
            if ($arr.Count -gt 0) {
                $nextCid = if ($obj.PSObject.Properties['nextCellId'] -and [int]$obj.nextCellId -gt $maxCell) { [int]$obj.nextCellId } else { $maxCell + 1 }
                if ($nextCid -lt 1) { $nextCid = 1 }
                foreach ($w in $arr) {
                    if ($w.id -eq 'world_default') {
                        if (-not $w.PSObject.Properties['cellId']) { $w | Add-Member -NotePropertyName 'cellId' -NotePropertyValue 0 }
                        else { $w.cellId = 0 }
                    } elseif (-not $w.PSObject.Properties['cellId']) {
                        # v3.8 separate-DB worlds start at (0,0); missing cellId becomes 0
                        $w | Add-Member -NotePropertyName 'cellId' -NotePropertyValue 0
                    }
                }
                $activeId = [string]$obj.activeId
                # Restore Open World DB only when that world is active and live world.db is missing
                if ($activeId -eq 'world_default' -and (-not (Test-Path -LiteralPath $liveDb)) -and (Test-Path -LiteralPath $legDef)) {
                    if (-not (Test-Path -LiteralPath $saveDir)) { New-Item -ItemType Directory -Force -Path $saveDir | Out-Null }
                    Copy-Item -LiteralPath $legDef -Destination $liveDb -Force
                }
                return [PSCustomObject]@{ activeId = $activeId; nextCellId = $nextCid; worlds = $arr }
            }
        } catch {}
    }
    # No registry yet: restore Open World DB if live file is missing
    if ((-not (Test-Path -LiteralPath $liveDb)) -and (Test-Path -LiteralPath $legDef)) {
        if (-not (Test-Path -LiteralPath $saveDir)) { New-Item -ItemType Directory -Force -Path $saveDir | Out-Null }
        Copy-Item -LiteralPath $legDef -Destination $liveDb -Force
    }
    $ini = Join-Path $gameDir 'Mods\LevelPoints.ini'
    $vSeed = 0; [void][int]::TryParse((Get-IniValue $ini 'WorldGen' 'WorldSeed' '0'), [ref]$vSeed)
    $vBiome = 0; [void][int]::TryParse((Get-IniValue $ini 'WorldGen' 'BiomeMode' '0'), [ref]$vBiome)
    $vTerr = 100; [void][int]::TryParse((Get-IniValue $ini 'WorldGen' 'TerrainScalePct' '100'), [ref]$vTerr)
    $vMobs = 0; [void][int]::TryParse((Get-IniValue $ini 'WorldGen' 'ExtraMobSpawns' '0'), [ref]$vMobs)
    $nowStr = (Get-Date).ToString('yyyy-MM-dd HH:mm')
    $def = [PSCustomObject]@{
        id                = 'world_default'
        name              = 'โลกหลัก (โลกเดิม)'
        cellId            = 0
        seed              = $vSeed
        enableWorldGen    = ((Get-IniValue $ini 'WorldGen' 'EnableWorldGen' '0') -ne '0')
        noOcean           = ((Get-IniValue $ini 'WorldGen' 'NoOcean' '0') -ne '0')
        unrestrictedSpawn = ((Get-IniValue $ini 'WorldGen' 'UnrestrictedSpawn' '0') -ne '0')
        autoRandomSeed    = ((Get-IniValue $ini 'WorldGen' 'AutoRandomSeed' '0') -ne '0')
        biomeMode         = $vBiome
        terrainScalePct   = $vTerr
        extraMobSpawns    = $vMobs
        createdAt         = $nowStr
        lastPlayed        = $nowStr
    }
    $arr = New-Object System.Collections.ArrayList
    [void]$arr.Add($def)
    $reg = [PSCustomObject]@{ activeId = 'world_default'; nextCellId = 1; worlds = $arr }
    Save-WorldRegistry $gameDir $reg
    return $reg
}

function Get-WorldBackupRoot([string]$gameDir) {
    return (Join-Path (Get-WorldsDir $gameDir) 'backups')
}

function Backup-WorldSnapshot([string]$gameDir, [string]$tag) {
    $stamp = (Get-Date).ToString('yyyyMMdd_HHmmss_fff')
    $root = Get-WorldBackupRoot $gameDir
    $parked = Join-Path $root 'parked'
    $deleted = Join-Path $root 'deleted'
    foreach ($d in @((Get-WorldsDir $gameDir), $root, $parked, $deleted)) {
        if (-not (Test-Path -LiteralPath $d)) { New-Item -ItemType Directory -Force -Path $d | Out-Null }
    }
    $snap = Join-Path $root ($tag + '_' + $stamp)
    New-Item -ItemType Directory -Force -Path $snap | Out-Null
    $liveDb = Join-Path $gameDir 'Save\world.db'
    $json = Get-WorldsRegistryPath $gameDir
    if (Test-Path -LiteralPath $liveDb) { Copy-Item -LiteralPath $liveDb -Destination (Join-Path $snap 'world.db') }
    if (Test-Path -LiteralPath $json) { Copy-Item -LiteralPath $json -Destination (Join-Path $snap 'worlds.json') }
    Get-ChildItem -LiteralPath (Get-WorldsDir $gameDir) -Filter '*.db' -File -ErrorAction SilentlyContinue | ForEach-Object {
        Copy-Item -LiteralPath $_.FullName -Destination (Join-Path $snap $_.Name)
    }
}

function Move-WorldDbSafe([string]$gameDir, [string]$src, [string]$dst) {
    if (-not (Test-Path -LiteralPath $src)) { return }
    if (Test-Path -LiteralPath $dst) {
        $stamp = (Get-Date).ToString('yyyyMMdd_HHmmss_fff')
        $parked = Join-Path (Get-WorldBackupRoot $gameDir) 'parked'
        if (-not (Test-Path -LiteralPath $parked)) { New-Item -ItemType Directory -Force -Path $parked | Out-Null }
        $parkName = ([IO.Path]::GetFileName($dst) + '.' + $stamp)
        Move-Item -LiteralPath $dst -Destination (Join-Path $parked $parkName)
    }
    Move-Item -LiteralPath $src -Destination $dst
}

function Switch-ActiveWorld([string]$gameDir, [string]$targetId) {
    $reg = Load-WorldRegistry $gameDir
    $target = $reg.worlds | Where-Object { $_.id -eq $targetId } | Select-Object -First 1
    if (-not $target) { throw "ไม่พบโปรไฟล์โลก: $targetId" }

    $oldId = [string]$reg.activeId
    $wDir = Get-WorldsDir $gameDir
    if (-not (Test-Path -LiteralPath $wDir)) { New-Item -ItemType Directory -Force -Path $wDir | Out-Null }
    $saveDir = Join-Path $gameDir 'Save'
    if (-not (Test-Path -LiteralPath $saveDir)) { New-Item -ItemType Directory -Force -Path $saveDir | Out-Null }

    # v3.8 protected swap: snapshot, park existing destination, never overwrite a world .db
    if ($oldId -and $oldId -ne $targetId) {
        Backup-WorldSnapshot $gameDir 'swap'
        $liveDb = Get-WorldDbPath $gameDir $oldId $true
        $oldDb  = Get-WorldDbPath $gameDir $oldId $false
        $tgtDb  = Get-WorldDbPath $gameDir $targetId $false
        if (Test-Path -LiteralPath $liveDb) {
            Move-WorldDbSafe $gameDir $liveDb $oldDb
        }
        if (Test-Path -LiteralPath $tgtDb) {
            Move-WorldDbSafe $gameDir $tgtDb $liveDb
        }
    }

    $reg.activeId = $targetId
    $target.lastPlayed = (Get-Date).ToString('yyyy-MM-dd HH:mm')
    Save-WorldRegistry $gameDir $reg
    Apply-WorldProfileToIni $gameDir $target
    return $target
}

function New-ManagedWorld([string]$gameDir, [hashtable]$spec, [bool]$switchNow = $true) {
    $reg = Load-WorldRegistry $gameDir
    $id = 'world_' + (Get-Date).ToString('yyyyMMdd_HHmmss') + '_' + (Get-Random -Minimum 100 -Maximum 999)
    $nowStr = (Get-Date).ToString('yyyy-MM-dd HH:mm')
    $name = if ($spec.name -and $spec.name.Trim()) { $spec.name.Trim() } else { "โลกใหม่ #$($reg.worlds.Count + 1)" }
    $prof = [PSCustomObject]@{
        id                = $id
        name              = $name
        cellId            = 0
        seed              = [int]$spec.seed
        enableWorldGen    = [bool]$spec.enableWorldGen
        noOcean           = [bool]$spec.noOcean
        unrestrictedSpawn = [bool]$spec.unrestrictedSpawn
        autoRandomSeed    = $false
        biomeMode         = [int]$spec.biomeMode
        terrainScalePct   = [int]$spec.terrainScalePct
        extraMobSpawns    = [int]$spec.extraMobSpawns
        createdAt         = $nowStr
        lastPlayed        = $nowStr
    }
    [void]$reg.worlds.Add($prof)
    Save-WorldRegistry $gameDir $reg
    if ($switchNow) {
        return (Switch-ActiveWorld $gameDir $id)
    }
    return $prof
}

function Copy-ManagedWorld([string]$gameDir, [string]$sourceId) {
    $reg = Load-WorldRegistry $gameDir
    $src = $reg.worlds | Where-Object { $_.id -eq $sourceId } | Select-Object -First 1
    if (-not $src) { throw 'ไม่พบโลกต้นฉบับที่ต้องการสำรอง' }
    $id = 'world_' + (Get-Date).ToString('yyyyMMdd_HHmmss') + '_' + (Get-Random -Minimum 100 -Maximum 999)
    $nowStr = (Get-Date).ToString('yyyy-MM-dd HH:mm')
    $clone = [PSCustomObject]@{
        id                = $id
        name              = "$($src.name) (สำเนา)"
        cellId            = 0
        seed              = [int]$src.seed
        enableWorldGen    = [bool]$src.enableWorldGen
        noOcean           = [bool]$src.noOcean
        unrestrictedSpawn = [bool]$src.unrestrictedSpawn
        autoRandomSeed    = [bool]$src.autoRandomSeed
        biomeMode         = [int]$src.biomeMode
        terrainScalePct   = [int]$src.terrainScalePct
        extraMobSpawns    = [int]$src.extraMobSpawns
        createdAt         = $nowStr
        lastPlayed        = $nowStr
    }
    [void]$reg.worlds.Add($clone)
    Save-WorldRegistry $gameDir $reg
    $srcDb = if ($reg.activeId -eq $sourceId) { Get-WorldDbPath $gameDir $sourceId $true } else { Get-WorldDbPath $gameDir $sourceId $false }
    $dstDb = Get-WorldDbPath $gameDir $id $false
    if (Test-Path -LiteralPath $srcDb) {
        if (Test-Path -LiteralPath $dstDb) { throw 'มีไฟล์โลกปลายทางอยู่แล้ว จึงไม่คัดลอกทับ' }
        Copy-Item -LiteralPath $srcDb -Destination $dstDb
    }
    return $clone
}

function Remove-ManagedWorld([string]$gameDir, [string]$targetId) {
    if ($targetId -eq 'world_default') { throw 'ไม่สามารถลบโลกหลัก (Open World) ได้' }
    $reg = Load-WorldRegistry $gameDir
    if ($reg.worlds.Count -le 1) { throw 'ต้องมีอย่างน้อย 1 โลกอยู่ในรายการ' }
    if ($reg.activeId -eq $targetId) {
        $other = $reg.worlds | Where-Object { $_.id -ne $targetId } | Select-Object -First 1
        [void](Switch-ActiveWorld $gameDir $other.id)
        $reg = Load-WorldRegistry $gameDir
    }
    $kept = New-Object System.Collections.ArrayList
    foreach ($w in $reg.worlds) { if ($w.id -ne $targetId) { [void]$kept.Add($w) } }
    $reg.worlds = $kept
    Save-WorldRegistry $gameDir $reg
    $db = Get-WorldDbPath $gameDir $targetId $false
    if (Test-Path -LiteralPath $db) {
        Backup-WorldSnapshot $gameDir 'delete'
        $stamp = (Get-Date).ToString('yyyyMMdd_HHmmss_fff')
        $deleted = Join-Path (Get-WorldBackupRoot $gameDir) 'deleted'
        if (-not (Test-Path -LiteralPath $deleted)) { New-Item -ItemType Directory -Force -Path $deleted | Out-Null }
        Move-Item -LiteralPath $db -Destination (Join-Path $deleted ($targetId + '.' + $stamp + '.db'))
    }
}

# --- Automated self-test mode (no GUI blocking) ---
if ($SelfTest) {
    $tmp = Join-Path ([System.IO.Path]::GetTempPath()) ('ThaiRPG_SelfTest_' + [Guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Force -Path $tmp | Out-Null
    try {
        # 1. Test INI read/write preserving existing character progress section
        $ini = Join-Path $tmp 'LevelPoints.ini'
        $seed = "[slot1-class4-4E6577]`r`ncombatV1=12,340,3`r`npoints=5,5,0,2,1,0,0,0,0`r`n"
        [System.IO.File]::WriteAllText($ini, $seed, [System.Text.UTF8Encoding]::new($false))
        Set-IniValue $ini 'Settings' 'KillMultiplier' '3'
        Set-IniValue $ini 'Controls' 'Mouse4' 'ACTIVE'
        Set-IniValue $ini 'Monsters' 'BossEnrageHpPct' '45'
        $vChar = Get-IniValue $ini 'slot1-class4-4E6577' 'combatV1' ''
        $vMult = Get-IniValue $ini 'Settings' 'KillMultiplier' '2'
        $vM4   = Get-IniValue $ini 'Controls' 'Mouse4' 'NONE'
        $vBoss = Get-IniValue $ini 'Monsters' 'BossEnrageHpPct' '40'
        if ($vChar -ne '12,340,3' -or $vMult -ne '3' -or $vM4 -ne 'ACTIVE' -or $vBoss -ne '45') {
            throw "INI round-trip failed: char=$vChar mult=$vMult m4=$vM4 boss=$vBoss"
        }

        # 2. Test mods-settings.cwb update preserving third-party mods
        $cwb = Join-Path $tmp 'mods-settings.cwb'
        [System.IO.File]::WriteAllText($cwb, "Mods\SomeOtherMod.dll:1`r`nMods\ThaiMod.dll:0`r`n", [System.Text.UTF8Encoding]::new($false))
        Set-ModsSettingsCwb $tmp @{ 'Mods\ThaiMod.dll' = $true; 'Mods\LevelPoints.dll' = $true; 'Mods\ItemDetails.dll' = $true } @()
        $cwbLines = [System.IO.File]::ReadAllLines($cwb)
        if (($cwbLines -notcontains 'Mods\SomeOtherMod.dll:1') -or ($cwbLines -notcontains 'Mods\ThaiMod.dll:1') -or ($cwbLines -notcontains 'Mods\LevelPoints.dll:1') -or ($cwbLines -notcontains 'Mods\ItemDetails.dll:1')) {
            throw "CWB write failed: $($cwbLines -join '; ')"
        }
        Set-ModsSettingsCwb $tmp @{} @('Mods\ThaiMod.dll', 'Mods\LevelPoints.dll', 'Mods\ItemDetails.dll')
        $cwbAfter = [System.IO.File]::ReadAllLines($cwb)
        if ($cwbAfter.Count -ne 1 -or $cwbAfter[0] -ne 'Mods\SomeOtherMod.dll:1') {
            throw "CWB uninstall cleanup failed: $($cwbAfter -join '; ')"
        }

        # 3. Test Font discovery & Cube World detection
        $fonts = Get-AvailableFonts $script:ModDir
        if ($fonts.Count -lt 1) { throw 'No Thai fonts discovered in mod/fonts' }
        $detected = Find-CubeWorldDir

        # 4. Test safe game-side backup protection (must NEVER overwrite English original with modded Thai files)
        $fakeGame = Join-Path $tmp 'FakeGame'
        New-Item -ItemType Directory -Force -Path $fakeGame | Out-Null
        $origDict = '<root><name id="Test">Sword</name></root>'
        $modDict  = '<root><name id="Test">ดาบภาษาไทย</name></root>'
        [System.IO.File]::WriteAllText((Join-Path $fakeGame 'dict_en.xml'), $origDict, [System.Text.UTF8Encoding]::new($false))
        $savedBakDir = $script:BakDir
        $script:BakDir = Join-Path $tmp 'EmptyInstallerBak'
        try {
            Install-BackupOriginals $fakeGame
            $gameBakDict = Join-Path (Get-GameBackupDir $fakeGame) 'dict_en.xml'
            if (-not (Test-Path -LiteralPath $gameBakDict) -or ([System.IO.File]::ReadAllText($gameBakDict) -ne $origDict)) {
                throw 'Game-side original backup failed'
            }
            # Simulate updating from a fresh zip folder after Thai mod is already installed
            [System.IO.File]::WriteAllText((Join-Path $fakeGame 'dict_en.xml'), $modDict, [System.Text.UTF8Encoding]::new($false))
            Install-BackupOriginals $fakeGame
            if ([System.IO.File]::ReadAllText($gameBakDict) -ne $origDict) {
                throw 'Existing original backup was overwritten!'
            }
            # Simulate fresh zip on an already-modded game with NO prior backup -> must NOT back up Thai dict as original
            Remove-Item -LiteralPath (Get-GameBackupDir $fakeGame) -Recurse -Force
            Install-BackupOriginals $fakeGame
            if (Test-Path -LiteralPath $gameBakDict) {
                throw 'Modded Thai dict_en.xml was mistakenly backed up as original!'
            }
        } finally {
            $script:BakDir = $savedBakDir
        }

        # 5. Test World Manager (v3.8 separate world.db files, cellId=0, INI WorldGen sync)
        $wmGame = Join-Path $tmp 'WmGame'
        New-Item -ItemType Directory -Force -Path (Join-Path $wmGame 'Save') | Out-Null
        [System.IO.File]::WriteAllText((Join-Path $wmGame 'Save\world.db'), 'WORLD_DEFAULT_DB', [System.Text.UTF8Encoding]::new($false))
        $r0 = Load-WorldRegistry $wmGame
        if ($r0.worlds.Count -ne 1 -or $r0.activeId -ne 'world_default' -or $r0.worlds[0].cellId -ne 0) { throw 'WorldManager init failed' }
        $wB = New-ManagedWorld $wmGame @{
            name = 'Frozen World'; seed = 7771234; enableWorldGen = $true; noOcean = $true;
            unrestrictedSpawn = $true; autoRandomSeed = $false; biomeMode = 4; terrainScalePct = 150; extraMobSpawns = 3
        } $true
        if ($wB.cellId -ne 0) { throw "Expected cellId=0 for separate-DB world, got $($wB.cellId)" }
        $savedDefault = Join-Path $wmGame 'Save\ThaiRPG_Worlds\world_default.db'
        if (-not (Test-Path -LiteralPath $savedDefault) -or [System.IO.File]::ReadAllText($savedDefault) -ne 'WORLD_DEFAULT_DB') { throw 'Switch must move live world.db into world_default.db' }
        if (Test-Path -LiteralPath (Join-Path $wmGame 'Save\world.db')) { throw 'New world must start without a live world.db so Cube World can generate it' }
        if ((Get-IniValue (Join-Path $wmGame 'Mods\LevelPoints.ini') 'WorldGen' 'WorldSeed' '0') -ne '7771234') { throw 'WorldGen seed sync failed' }
        if ((Get-IniValue (Join-Path $wmGame 'Mods\LevelPoints.ini') 'WorldGen' 'UnrestrictedSpawn' '0') -ne '1') { throw 'WorldGen UnrestrictedSpawn sync failed' }
        [System.IO.File]::WriteAllText((Join-Path $wmGame 'Save\world.db'), 'WORLD_B_DB', [System.Text.UTF8Encoding]::new($false))
        [void](Switch-ActiveWorld $wmGame 'world_default')
        if ([System.IO.File]::ReadAllText((Join-Path $wmGame 'Save\world.db')) -ne 'WORLD_DEFAULT_DB') { throw 'Switch back must restore world_default.db' }
        if ([System.IO.File]::ReadAllText((Join-Path $wmGame "Save\ThaiRPG_Worlds\$($wB.id).db")) -ne 'WORLD_B_DB') { throw 'Switch back must store World B db separately' }
        Remove-ManagedWorld $wmGame $wB.id
        if (Test-Path -LiteralPath (Join-Path $wmGame "Save\ThaiRPG_Worlds\$($wB.id).db")) { throw 'Deleting a world must also delete its .db file' }
        $blockedDefault = $false
        try { Remove-ManagedWorld $wmGame 'world_default' } catch { $blockedDefault = $true }
        if (-not $blockedDefault) { throw 'world_default must never be deletable!' }
        $wC = New-ManagedWorld $wmGame @{
            name = 'Volcanic World'; seed = 999111; enableWorldGen = $true; noOcean = $false;
            unrestrictedSpawn = $true; autoRandomSeed = $false; biomeMode = 3; terrainScalePct = 125; extraMobSpawns = 2
        } $false
        if ($wC.cellId -ne 0) { throw "New separate-DB world must keep cellId=0, got $($wC.cellId)" }
        [void](Switch-ActiveWorld $wmGame 'world_default')
        if ((Load-WorldRegistry $wmGame).activeId -ne 'world_default') { throw 'Switch back to world_default failed' }
        if ([System.IO.File]::ReadAllText((Join-Path $wmGame 'Save\world.db')) -ne 'WORLD_DEFAULT_DB') { throw 'world_default.db must remain intact after extra world create' }

        Write-Output "SELFTEST_PASS: Fonts=$($fonts.Count) DefaultFont=$($fonts[0].FileName) DetectedGame='$detected' BackupGuard=OK WorldManager=OK"
        exit 0
    } finally {
        if (Test-Path -LiteralPath $tmp) { Remove-Item -LiteralPath $tmp -Recurse -Force -ErrorAction SilentlyContinue }
    }
}

# ==============================================================================
# UI Helpers & Dark-Slate + Mint/Gold Palette
# ==============================================================================
function ColorHex([string]$hex) { [System.Drawing.ColorTranslator]::FromHtml("#$hex") }
function UiFont([single]$px, [string]$weight = 'Regular') {
    [System.Drawing.Font]::new('Leelawadee UI', $px, [System.Drawing.FontStyle]$weight, [System.Drawing.GraphicsUnit]::Pixel)
}

$C_BG       = ColorHex '0D1526'
$C_HERO     = ColorHex '102136'
$C_TABBAR   = ColorHex '111C30'
$C_CARD     = ColorHex '162238'
$C_CARD_BD  = ColorHex '2A3C58'
$C_INPUT    = ColorHex '0A111F'
$C_TEXT     = ColorHex 'F1F5F9'
$C_MUTED    = ColorHex '94A3B8'
$C_MINT     = ColorHex '5EEAD4'
$C_MINT_HV  = ColorHex '86F5E4'
$C_GOLD     = ColorHex 'FBBF24'
$C_BLUE     = ColorHex '60A5FA'
$C_GREEN    = ColorHex '4ADE80'
$C_RED      = ColorHex 'F87171'

function Place($parent, $control, [int]$x, [int]$y, [int]$w, [int]$h) {
    $control.SetBounds($x, $y, $w, $h)
    $parent.Controls.Add($control)
    return $control
}

function New-Card($parent, [int]$x, [int]$y, [int]$w, [int]$h, $bg = $null) {
    $p = New-Object System.Windows.Forms.Panel
    $p.SetBounds($x, $y, $w, $h)
    $p.BackColor = if ($bg) { $bg } else { $C_CARD }
    $p.Add_Paint({
        param($sender, $e)
        $pen = New-Object System.Drawing.Pen($C_CARD_BD, 1)
        $e.Graphics.DrawRectangle($pen, 0, 0, $sender.Width - 1, $sender.Height - 1)
        $pen.Dispose()
    })
    $parent.Controls.Add($p)
    return $p
}

function Caption($parent, [string]$value, [int]$x, [int]$y, [int]$w, [int]$h, [single]$px, $color, [string]$weight = 'Regular', [string]$align = 'MiddleLeft') {
    $c = Place $parent ([System.Windows.Forms.Label]::new()) $x $y $w $h
    $c.UseMnemonic = $false
    $c.Text = $value
    $c.Font = UiFont $px $weight
    $c.TextAlign = $align
    $c.ForeColor = $color
    $c.BackColor = [System.Drawing.Color]::Transparent
    return $c
}

function Style-FlatBtn($btn, $bg, $hoverBg, $fg) {
    $btn.FlatStyle = 'Flat'
    $btn.FlatAppearance.BorderSize = 0
    $btn.FlatAppearance.MouseOverBackColor = $hoverBg
    $btn.FlatAppearance.MouseDownBackColor = $bg
    $btn.BackColor = $bg
    $btn.ForeColor = $fg
    $btn.Cursor = [System.Windows.Forms.Cursors]::Hand
}

function ActionButton($parent, [string]$value, [int]$x, [int]$y, [int]$w, [int]$h, [string]$bgHex, [string]$hvHex, [string]$fgHex, [single]$px = 15) {
    $c = Place $parent ([System.Windows.Forms.Button]::new()) $x $y $w $h
    $c.UseMnemonic = $false
    $c.Text = $value
    $c.Font = UiFont $px Bold
    Style-FlatBtn $c (ColorHex $bgHex) (ColorHex $hvHex) (ColorHex $fgHex)
    return $c
}

function New-DarkCombo($parent, [int]$x, [int]$y, [int]$w, [int]$h, [single]$px = 13.5) {
    $cb = Place $parent ([System.Windows.Forms.ComboBox]::new()) $x $y $w $h
    $cb.DropDownStyle = 'DropDownList'
    $cb.FlatStyle = 'Flat'
    $cb.DrawMode = 'OwnerDrawFixed'
    $cb.ItemHeight = 22
    $cb.BackColor = $C_INPUT
    $cb.ForeColor = $C_TEXT
    $cb.Font = UiFont $px
    $cb.Add_DrawItem({
        param($sender, $e)
        $isSel = (($e.State -band [System.Windows.Forms.DrawItemState]::Selected) -ne 0) -and (($e.State -band [System.Windows.Forms.DrawItemState]::ComboBoxEdit) -eq 0)
        $bgCol = if ($isSel) { ColorHex '1F3654' } else { $C_INPUT }
        $fgCol = if ($isSel) { $C_MINT } else { $C_TEXT }
        $br = New-Object System.Drawing.SolidBrush($bgCol)
        $e.Graphics.FillRectangle($br, $e.Bounds)
        $br.Dispose()
        if ($e.Index -ge 0 -and $e.Index -lt $sender.Items.Count) {
            $txt = [string]$sender.Items[$e.Index]
            $rect = New-Object System.Drawing.Rectangle(($e.Bounds.X + 4), $e.Bounds.Y, ($e.Bounds.Width - 6), $e.Bounds.Height)
            [System.Windows.Forms.TextRenderer]::DrawText(
                $e.Graphics, $txt, $sender.Font, $rect, $fgCol,
                ([System.Windows.Forms.TextFormatFlags]::VerticalCenter -bor [System.Windows.Forms.TextFormatFlags]::Left -bor [System.Windows.Forms.TextFormatFlags]::EndEllipsis -bor [System.Windows.Forms.TextFormatFlags]::NoPrefix)
            )
        }
    })
    return $cb
}

function New-DarkCheck($parent, [string]$text, [int]$x, [int]$y, [int]$w, [int]$h, [single]$px = 14, $color = $null, [string]$weight = 'Regular') {
    $chk = Place $parent ([System.Windows.Forms.CheckBox]::new()) $x $y $w $h
    $chk.UseMnemonic = $false
    $chk.Text = $text
    $chk.Font = UiFont $px $weight
    $chk.ForeColor = if ($color) { $color } else { $C_TEXT }
    $chk.BackColor = [System.Drawing.Color]::Transparent
    $chk.Cursor = [System.Windows.Forms.Cursors]::Hand
    return $chk
}

function New-DarkNum($parent, [int]$x, [int]$y, [int]$w, [int]$h, [int]$min, [int]$max, [int]$val) {
    $n = Place $parent ([System.Windows.Forms.NumericUpDown]::new()) $x $y $w $h
    $n.Minimum = $min
    $n.Maximum = $max
    $n.Value = $val
    $n.BackColor = $C_INPUT
    $n.ForeColor = $C_TEXT
    $n.BorderStyle = 'FixedSingle'
    $n.Font = UiFont 14 Bold
    $n.TextAlign = 'Center'
    return $n
}

# ==============================================================================
# Main Window
# ==============================================================================
$form = [System.Windows.Forms.Form]::new()
$form.Text = 'Cube World  |  ตัวติดตั้งม็อดภาษาไทย & ThaiRPG Overhaul v4.1.0.0'
$form.StartPosition = 'CenterScreen'
$form.ShowIcon = $false
$form.FormBorderStyle = 'FixedSingle'
$form.MaximizeBox = $false
$form.AutoScaleMode = 'None'
$form.Font = UiFont 14
$form.BackColor = $C_BG
$form.ForeColor = $C_TEXT
$form.ClientSize = [System.Drawing.Size]::new(820, 668)
$form.AutoScroll = $true

$work = [System.Windows.Forms.Screen]::PrimaryScreen.WorkingArea
if ($work.Height -lt 705 -or $work.Width -lt 840) {
    $form.ClientSize = [System.Drawing.Size]::new([Math]::Min(840, $work.Width - 20), [Math]::Min(668, $work.Height - 52))
}

# --- Hero Header (0..108) ---
$hero = Place $form ([System.Windows.Forms.Panel]::new()) 0 0 820 108
$hero.BackColor = $C_HERO
$logoFile = Join-Path $script:ModDir 'logo.bmp'
$script:HeroArt = $null
if (Test-Path -LiteralPath $logoFile) {
    try {
        $srcImg = [System.Drawing.Image]::FromFile($logoFile)
        $script:HeroArt = [System.Drawing.Bitmap]::new($srcImg)
        $srcImg.Dispose()
        $hero.Add_Paint({
            param($sender, $e)
            if ($script:HeroArt) {
                $rect = [System.Drawing.Rectangle]::new(456, 0, 364, 108)
                $e.Graphics.DrawImage($script:HeroArt, $rect, 0, [int]($script:HeroArt.Height * 0.44), $script:HeroArt.Width, [int]($script:HeroArt.Height * 0.45), [System.Drawing.GraphicsUnit]::Pixel)
                $fadeRect = [System.Drawing.Rectangle]::new(452, 0, 368, 108)
                $fade = [System.Drawing.Drawing2D.LinearGradientBrush]::new($fadeRect, $sender.BackColor, [System.Drawing.Color]::FromArgb(0, $sender.BackColor), 0.0)
                $e.Graphics.FillRectangle($fade, $fadeRect)
                $fade.Dispose()
            }
        })
    } catch {}
}

$null = Caption $hero 'C U B E   W O R L D     /     T H A I R P G   O V E R H A U L' 24 12 460 22 12.5 $C_MINT Bold
$null = Caption $hero 'ม็อดภาษาไทย & ThaiRPG' 22 32 355 44 29 $C_TEXT Bold
$badge = Caption $hero 'v4.1.0.0' 372 42 78 26 14 $C_GOLD Bold 'MiddleCenter'
$badge.BackColor = ColorHex '3A2E14'
$null = Caption $hero 'ชุดติดตั้งและจัดการม็อดครบวงจร  •  ภาษาไทย + โซนความโหด + มอนฉายา + บอสคลั่ง + โรงตีเหล็ก NPC' 24 77 560 22 13 $C_MUTED

# --- Tab Navigation Bar (108..152) ---
$tabBar = Place $form ([System.Windows.Forms.Panel]::new()) 0 108 820 44
$tabBar.BackColor = $C_TABBAR
$tabBottomLine = Place $tabBar ([System.Windows.Forms.Panel]::new()) 0 43 820 1
$tabBottomLine.BackColor = $C_CARD_BD

$btnTab1 = ActionButton $tabBar '1. ติดตั้ง & ฟอนต์'      20  0 190 41 '111C30' '1A2942' '5EEAD4' 13.5
$btnTab2 = ActionButton $tabBar '2. ตั้งค่า ThaiRPG'      214 0 190 41 '111C30' '1A2942' '94A3B8' 13.5
$btnTab3 = ActionButton $tabBar '3. จัดการโลก (Worlds)'   408 0 190 41 '111C30' '1A2942' '94A3B8' 13.5
$btnTab4 = ActionButton $tabBar '4. คู่มือปุ่มลัด & โซน'  602 0 198 41 '111C30' '1A2942' '94A3B8' 13.5
$tabIndicator = Place $tabBar ([System.Windows.Forms.Panel]::new()) 20 40 190 3
$tabIndicator.BackColor = $C_MINT

# --- Tab Content Panels (152..628, height 476) ---
$pnlTab1 = Place $form ([System.Windows.Forms.Panel]::new()) 0 152 820 476
$pnlTab1.BackColor = $C_BG
$pnlTab2 = Place $form ([System.Windows.Forms.Panel]::new()) 0 152 820 476
$pnlTab2.BackColor = $C_BG
$pnlTab2.Visible = $false
$pnlTab3 = Place $form ([System.Windows.Forms.Panel]::new()) 0 152 820 476
$pnlTab3.BackColor = $C_BG
$pnlTab3.Visible = $false
$pnlTab4 = Place $form ([System.Windows.Forms.Panel]::new()) 0 152 820 476
$pnlTab4.BackColor = $C_BG
$pnlTab4.Visible = $false

# ==============================================================================
# TAB 1: ติดตั้ง & จัดการม็อด
# ==============================================================================
$cardDir = New-Card $pnlTab1 20 14 780 118
$lblDot1    = Caption $cardDir '●' 16 10 20 26 15 $C_MINT
$lblStatus1 = Caption $cardDir '' 38 10 726 26 15.5 $C_TEXT Bold
$lblDot2    = Caption $cardDir '●' 16 36 20 22 13 $C_MUTED
$lblStatus2 = Caption $cardDir '' 38 36 726 22 13.5 $C_MUTED

$div1 = Place $cardDir ([System.Windows.Forms.Panel]::new()) 16 66 748 1
$div1.BackColor = $C_CARD_BD

$null = Caption $cardDir 'โฟลเดอร์เกม' 16 76 102 32 14.5 $C_TEXT Bold
$fieldDir = Place $cardDir ([System.Windows.Forms.Panel]::new()) 122 76 512 32
$fieldDir.BackColor = $C_INPUT
$txtDir = Place $fieldDir ([System.Windows.Forms.TextBox]::new()) 10 7 492 20
$txtDir.BorderStyle = 'None'
$txtDir.BackColor = $C_INPUT
$txtDir.ForeColor = $C_TEXT
$txtDir.Font = UiFont 13
$txtDir.Text = Find-CubeWorldDir

$btnBrowse = ActionButton $cardDir 'เลือกโฟลเดอร์' 644 76 120 32 '243752' '334D70' 'FFFFFF' 13.5

# Card 2: Mod Components + Font & Loader Mode
$cardOpts = New-Card $pnlTab1 20 142 780 186

# Left column: Components
$null = Caption $cardOpts 'เลือกส่วนประกอบที่จะติดตั้ง' 16 10 380 24 14.5 $C_MINT Bold

$chkThai = New-DarkCheck $cardOpts 'ม็อดภาษาไทย (ThaiMod.dll + dict_en.xml + โลโก้ภาษาไทย)' 18 40 412 24 14 $C_TEXT Bold
$chkThai.Checked = $true
$null = Caption $cardOpts 'แปลเมนู ไอเทม สกิล เผ่า และ UI ภาษาไทยครบทุกหน้า' 38 62 392 18 12 $C_MUTED

$chkRpg = New-DarkCheck $cardOpts 'ThaiRPG Overhaul 3.8 (LevelPoints.dll)' 18 88 412 24 14 $C_GOLD Bold
$chkRpg.Checked = $true
$null = Caption $cardOpts 'ปลดล็อกข้ามโซน • 8 เผ่า • สกิล Z/X/C • โรงตีเหล็ก NPC • โซน/ฉายา/บอสคลั่ง' 38 110 398 18 12 $C_MUTED

$hasItemDetailsSrc = Test-Path -LiteralPath (Join-Path $script:ModDir 'Mods\ItemDetails.dll')
$chkItem = New-DarkCheck $cardOpts 'ItemDetails ภาษาไทย [F2] (ItemDetails.dll + items-th.tsv)' 18 136 412 24 14 $C_BLUE Bold
$chkItem.Checked = $hasItemDetailsSrc
$chkItem.Enabled = $hasItemDetailsSrc
$itemSubText = if ($hasItemDetailsSrc) { 'พรีวิวเมื่อชี้ไอเทมยังรอยืนยันในเกม • กด F2 เปิดคู่มือทุกหมวด' } else { '(ไม่พบ ItemDetails.dll ในชุดติดตั้งนี้)' }
$null = Caption $cardOpts $itemSubText 38 158 398 18 12 $C_MUTED

# Vertical divider
$vdiv = Place $cardOpts ([System.Windows.Forms.Panel]::new()) 442 14 1 158
$vdiv.BackColor = $C_CARD_BD

# Right column: Font + Loader Mode
$null = Caption $cardOpts 'ฟอนต์ภาษาไทยในเกม' 458 10 210 24 14.5 $C_MINT Bold
$cmbFont = New-DarkCombo $cardOpts 458 38 220 28 13
$script:FontList = Get-AvailableFonts $script:ModDir
foreach ($f in $script:FontList) { [void]$cmbFont.Items.Add($f.Label) }
if ($cmbFont.Items.Count -gt 0) { $cmbFont.SelectedIndex = 0 }
$btnApplyFont = ActionButton $cardOpts 'ใช้ฟอนต์นี้' 684 37 82 28 '243752' '334D70' '5EEAD4' 12.5

$null = Caption $cardOpts 'โหมดตัวโหลดม็อด (Mod Loader)' 458 84 300 24 14.5 $C_MINT Bold
$cmbLoader = New-DarkCombo $cardOpts 458 112 308 28 13
[void]$cmbLoader.Items.Add('ชุด ThaiRPG เต็มระบบ (CML 7.3 — แนะนำ)')
[void]$cmbLoader.Items.Add('ใช้งานร่วมกับ Cube World Retouch')
$cmbLoader.SelectedIndex = 0
$lblLoaderHint = Caption $cardOpts 'ใช้ CubeModLoader 7.3 (ถ้ามี Retouch จะพักไว้เป็น .disabled)' 458 144 310 32 11.5 $C_MUTED 'Regular' 'TopLeft'

$cmbLoader.Add_SelectedIndexChanged({
    if ($cmbLoader.SelectedIndex -eq 0) {
        $lblLoaderHint.Text = 'ใช้ CubeModLoader 7.3 (ถ้ามี Retouch จะพักไว้เป็น .disabled)'
    } else {
        $lblLoaderHint.Text = 'เปิดใช้ CubeWorldRetouch.fip และอัปเดตคำแปลสกิล/สัตว์เลี้ยงให้อัตโนมัติ'
    }
})

# Main Action Buttons
$btnInstall   = ActionButton $pnlTab1 'ติดตั้ง / อัปเดตม็อด' 20 338 310 44 '5EEAD4' '86F5E4' '072B27' 16
$btnPlay      = ActionButton $pnlTab1 'เปิดเกมผ่าน Steam' 342 338 220 44 '243752' '334D70' 'FFFFFF' 15
$btnUninstall = ActionButton $pnlTab1 'ถอนการติดตั้งทั้งหมด' 574 338 226 44 '2B1B24' '4F2434' 'FCA5A5' 14.5

# Log Box
$cardLog = New-Card $pnlTab1 20 392 780 76 $C_INPUT
$txtLog = Place $cardLog ([System.Windows.Forms.TextBox]::new()) 12 8 756 60
$txtLog.Multiline = $true
$txtLog.ReadOnly = $true
$txtLog.ScrollBars = 'Vertical'
$txtLog.BorderStyle = 'None'
$txtLog.BackColor = $C_INPUT
$txtLog.ForeColor = ColorHex 'C4D4E8'
$txtLog.Font = UiFont 13

# ==============================================================================
# TAB 2: ตั้งค่า ThaiRPG, การสร้างโลก & ปุ่มเมาส์ (LevelPoints.ini)
# ==============================================================================
$cardCore = New-Card $pnlTab2 20 8 384 166
$null = Caption $cardCore 'ระบบหลัก ThaiRPG (ปรับในเกมได้ด้วยปุ่ม [O])' 14 6 356 20 13 $C_MINT Bold

$chkIniRegion  = New-DarkCheck $cardCore 'ปลดล็อกข้ามโซน (RegionUnlock)' 14 28 356 21 12.5 $C_TEXT
$chkIniZones   = New-DarkCheck $cardCore 'เปิดระบบโซนความโหด Ring 0–5+ (EnableZones)' 14 50 356 21 12.5 $C_TEXT
$chkIniAffix   = New-DarkCheck $cardCore 'เปิดมอนสเตอร์ฉายา Elite/Champ/Mythic' 14 72 356 21 12.5 $C_TEXT
$chkIniEnrage  = New-DarkCheck $cardCore 'เปิดบอสคลั่งเฟส 2 (EnableBossEnrage)' 14 94 356 21 12.5 $C_TEXT
$chkIniHud     = New-DarkCheck $cardCore 'แสดง HUD มุมซ้ายบน' 14 116 174 21 12 $C_MUTED
$chkIniTrack   = New-DarkCheck $cardCore 'แถบติดตามเควส [L]' 194 116 176 21 12 $C_MUTED

$null = Caption $cardCore 'อัตราคูณ EXP จากมอน (F7):' 14 139 185 24 12.5 $C_GOLD Bold
$cmbIniExp = New-DarkCombo $cardCore 204 138 166 24 12
@('x1 — ปกติ', 'x2 — แนะนำ', 'x3 — เร็ว', 'x5 — เร็วมาก') | ForEach-Object { [void]$cmbIniExp.Items.Add($_) }
$cmbIniExp.SelectedIndex = 1

# Right Card: Monster Chances & Boss Enrage
$cardMon = New-Card $pnlTab2 416 8 384 166
$null = Caption $cardMon 'ปรับความโหดมอนฉายา & บอสคลั่ง' 14 6 356 20 13 $C_GOLD Bold

$null = Caption $cardMon 'โอกาสเกิด Elite (%)' 14 31 240 22 12.5 $C_TEXT
$numElite = New-DarkNum $cardMon 272 29 96 24 0 80 14

$null = Caption $cardMon 'โอกาสเกิด Champion (%)' 14 59 240 22 12.5 $C_TEXT
$numChamp = New-DarkNum $cardMon 272 57 96 24 0 50 6

$null = Caption $cardMon 'โอกาสเกิด Mythic (%)' 14 87 240 22 12.5 $C_TEXT
$numMythic = New-DarkNum $cardMon 272 85 96 24 0 30 2

$null = Caption $cardMon 'HP บอสเข้าเฟสคลั่ง (%)' 14 115 240 22 12.5 $C_TEXT
$numEnrage = New-DarkNum $cardMon 272 113 96 24 10 90 40

$null = Caption $cardMon 'ข้อมูลเลเวลและแต้มตัวละครใน LevelPoints.ini จะไม่ถูกแก้ไข' 14 142 356 18 11 $C_MUTED

# Middle Card: World Generation ([WorldGen] + World Seed)
$cardWg = New-Card $pnlTab2 20 180 780 116
$null = Caption $cardWg 'ปรับแต่งการสร้างโลก & สุ่ม Seed [WorldGen]  (ปรับสดๆ ในเกมได้ที่ปุ่ม [O])' 14 6 520 20 13 $C_MINT Bold
$btnNewWorld = ActionButton $cardWg 'รีเซ็ตโลกใหม่ (สำรอง world.db)' 544 5 222 24 '2E2340' '443360' 'FBBF24' 11.5

$chkWgEnable   = New-DarkCheck $cardWg 'เปิดปรับแต่งสร้างโลก'   14  30 166 21 11.5 $C_GOLD Bold
$chkWgNoOcean  = New-DarkCheck $cardWg 'ปิดมหาสมุทร (NoOcean)'  186 30 166 21 11.5 $C_TEXT
$chkWgSpawn    = New-DarkCheck $cardWg 'ปลดล็อกจุดเกิดทุกไบโอม' 358 30 174 21 11.5 $C_MINT Bold
$chkWgAutoSeed = New-DarkCheck $cardWg 'สุ่ม Seed ทุกเปิดเกม'   538 30 228 21 11.5 $C_BLUE Bold

$null = Caption $cardWg 'โหมดไบโอม:' 14 56 196 18 11.5 $C_MUTED Bold
$cmbWgBiome = New-DarkCombo $cardWg 14 76 196 26 11.5
@('0: ปกติ (ตามตัวเกม)', '1: เรียงตามโซน Ring 0–5+', '2: ป่าเขียวและทุ่งหญ้า', '3: แดนมืดและภูเขาไฟ', '4: หิมะและภูเขาสูง') | ForEach-Object { [void]$cmbWgBiome.Items.Add($_) }
$cmbWgBiome.SelectedIndex = 0

$null = Caption $cardWg 'ความสูงภูเขา:' 220 56 140 18 11.5 $C_MUTED Bold
$cmbWgTerrain = New-DarkCombo $cardWg 220 76 140 26 11.5
@('75% — ราบเรียบ', '100% — ปกติ', '125% — ภูเขาสูง', '150% — อลังการ') | ForEach-Object { [void]$cmbWgTerrain.Items.Add($_) }
$cmbWgTerrain.SelectedIndex = 1

$null = Caption $cardWg 'ฝูงมอน (+0–4):' 370 56 94 18 11.5 $C_MUTED Bold
$numWgMobs = New-DarkNum $cardWg 370 76 84 26 0 4 0

$null = Caption $cardWg 'World Seed (0 = ตามเกม):' 464 56 164 18 11.5 $C_GOLD Bold
$fieldSeed = Place $cardWg ([System.Windows.Forms.Panel]::new()) 464 76 132 26
$fieldSeed.BackColor = $C_INPUT
$txtWgSeed = Place $fieldSeed ([System.Windows.Forms.TextBox]::new()) 8 5 116 18
$txtWgSeed.BorderStyle = 'None'
$txtWgSeed.BackColor = $C_INPUT
$txtWgSeed.ForeColor = $C_GOLD
$txtWgSeed.Font = UiFont 12.5 Bold
$txtWgSeed.TextAlign = 'Center'
$txtWgSeed.Text = '0'

$btnRandSeed  = ActionButton $cardWg 'สุ่ม Seed' 602 76 92 26 '245044' '32705E' '5EEAD4' 12
$btnClearSeed = ActionButton $cardWg 'เดิม (0)' 700 76 66 26 '243752' '334D70' 'C4D4E8' 11.5

# Bottom Card: Mouse 3 / 4 / 5 Custom Key Binds
$cardMouse = New-Card $pnlTab2 20 302 780 90
$null = Caption $cardMouse 'ตั้งค่าปุ่มเมาส์เสริม [Controls]  (ไม่ต้องใช้โปรแกรมภายนอก)' 14 6 600 20 13 $C_MINT Bold

$script:BindChoices = @(
    @{ Code = 'NONE';   Label = 'NONE — ไม่ตั้งค่า' }
    @{ Code = 'ACTIVE'; Label = 'ACTIVE — ปลุกพลัง' }
    @{ Code = 'STATUS'; Label = 'STATUS — หน้าสเตตัส [P]' }
    @{ Code = 'QUESTS'; Label = 'QUESTS — กระดานเควส [L]' }
    @{ Code = 'DASH'; Label = 'DASH — พุ่งหลบ' }
    @{ Code = '1'; Label = '1 — ไอเทมด่วน' }
    @{ Code = 'G'; Label = 'G — เดินช้า' }
    @{ Code = 'CTRL';   Label = 'CTRL — กลิ้งหลบ' }
    @{ Code = 'SPACE';  Label = 'SPACE — กดค้าง Space (กระโดด)' }
    @{ Code = 'TAB';    Label = 'TAB — ปุ่ม Tab' }
    @{ Code = 'V'; Label = 'V — คราฟต์' }
    @{ Code = 'Q';      Label = 'Q — สกิลอาชีพ' }
    @{ Code = 'E';      Label = 'E — ปุ่ม E' }
    @{ Code = 'R';      Label = 'R — ปุ่ม R' }
    @{ Code = 'F';      Label = 'F — ปุ่ม F' }
)

$null = Caption $cardMouse 'Mouse 3 (ปุ่มกลาง / ลูกกลิ้ง)' 14 30 236 18 12 $C_TEXT Bold
$cmbM3 = New-DarkCombo $cardMouse 14 52 236 26 12

$null = Caption $cardMouse 'Mouse 4 (ปุ่มข้างล่าง)' 272 30 236 18 12 $C_TEXT Bold
$cmbM4 = New-DarkCombo $cardMouse 272 52 236 26 12

$null = Caption $cardMouse 'Mouse 5 (ปุ่มข้างบน)' 528 30 236 18 12 $C_TEXT Bold
$cmbM5 = New-DarkCombo $cardMouse 528 52 236 26 12

foreach ($cb in @($cmbM3, $cmbM4, $cmbM5)) {
    foreach ($opt in $script:BindChoices) { [void]$cb.Items.Add($opt.Label) }
}

# Tab 2 Action Buttons & Status
$btnSaveIni    = ActionButton $pnlTab2 'บันทึกการตั้งค่าลง LevelPoints.ini' 20 398 310 38 '5EEAD4' '86F5E4' '072B27' 14.5
$btnResetIni   = ActionButton $pnlTab2 'คืนค่าเริ่มต้น v4.1.0.0' 342 398 185 38 '243752' '334D70' 'FFFFFF' 13.5
$btnOpenIni    = ActionButton $pnlTab2 'เปิด LevelPoints.ini (Notepad)' 539 398 261 38 '1E2E47' '2C4161' 'C4D4E8' 13.5
$lblIniStatus  = Caption $pnlTab2 '' 22 442 776 22 12.5 $C_MINT

# ==============================================================================
# TAB 3: จัดการโลก (World Manager — สลับหลายโลกได้เหมือน Cube World Alpha)
# ==============================================================================
$cardWList = New-Card $pnlTab3 20 12 380 426
$null = Caption $cardWList 'โลกทั้งหมดในเครื่อง (Save\ThaiRPG_Worlds)' 14 10 352 22 14 $C_MINT Bold
$null = Caption $cardWList 'เลือกโลกแล้วกดสลับได้ทันที • ตัวละครและแต้มเลเวลจะยังอยู่ครบ' 14 32 352 18 11.5 $C_MUTED

$lstWorlds = Place $cardWList ([System.Windows.Forms.ListBox]::new()) 14 56 352 248
$lstWorlds.BackColor = $C_INPUT
$lstWorlds.ForeColor = $C_TEXT
$lstWorlds.BorderStyle = 'FixedSingle'
$lstWorlds.Font = UiFont 12.5
$lstWorlds.DrawMode = 'OwnerDrawFixed'
$lstWorlds.ItemHeight = 46
$lstWorlds.Add_DrawItem({
    param($sender, $e)
    if ($e.Index -lt 0 -or $e.Index -ge $sender.Items.Count) { return }
    $isSel = ($e.State -band [System.Windows.Forms.DrawItemState]::Selected) -ne 0
    $bgCol = if ($isSel) { ColorHex '1D3554' } else { $C_INPUT }
    $br = New-Object System.Drawing.SolidBrush($bgCol)
    $e.Graphics.FillRectangle($br, $e.Bounds)
    $br.Dispose()
    $pen = New-Object System.Drawing.Pen($C_CARD_BD, 1)
    $e.Graphics.DrawLine($pen, $e.Bounds.Left, $e.Bounds.Bottom - 1, $e.Bounds.Right, $e.Bounds.Bottom - 1)
    $pen.Dispose()
    $it = $sender.Items[$e.Index]
    $r1 = New-Object System.Drawing.Rectangle(($e.Bounds.X + 8), ($e.Bounds.Y + 4), ($e.Bounds.Width - 16), 20)
    $r2 = New-Object System.Drawing.Rectangle(($e.Bounds.X + 8), ($e.Bounds.Y + 24), ($e.Bounds.Width - 16), 18)
    $f1 = UiFont 13 Bold
    $f2 = UiFont 11
    $c1 = if ($it.IsActive) { $C_MINT } else { $C_TEXT }
    $c2 = if ($it.IsActive) { $C_GOLD } else { $C_MUTED }
    [System.Windows.Forms.TextRenderer]::DrawText($e.Graphics, $it.Title, $f1, $r1, $c1, ([System.Windows.Forms.TextFormatFlags]::Left -bor [System.Windows.Forms.TextFormatFlags]::EndEllipsis -bor [System.Windows.Forms.TextFormatFlags]::NoPrefix))
    [System.Windows.Forms.TextRenderer]::DrawText($e.Graphics, $it.Meta, $f2, $r2, $c2, ([System.Windows.Forms.TextFormatFlags]::Left -bor [System.Windows.Forms.TextFormatFlags]::EndEllipsis -bor [System.Windows.Forms.TextFormatFlags]::NoPrefix))
    $f1.Dispose(); $f2.Dispose()
})

$btnWmSwitch = ActionButton $cardWList 'สลับไปโลกนี้ (แยกไฟล์ .db)'  14  314 352 36 '5EEAD4' '86F5E4' '072B27' 14
$btnWmClone  = ActionButton $cardWList 'คัดลอกโลกพร้อมไฟล์ .db'   14  358 172 32 '243752' '334D70' 'FFFFFF' 12
$btnWmDelete = ActionButton $cardWList 'ลบโลกที่เลือก'           194 358 172 32 '2B1B24' '4F2434' 'FCA5A5' 12.5
$lblWmHint   = Caption $cardWList '★ = โลกที่ใช้อยู่ • แต่ละโลกแยกไฟล์ Save\ThaiRPG_Worlds\<id>.db' 14 396 352 20 11 $C_MUTED

# Right Card: Create New World Profile
$cardWNew = New-Card $pnlTab3 412 12 388 426
$null = Caption $cardWNew 'สร้างโลกใบใหม่ (New World Profile)' 14 10 360 22 14 $C_GOLD Bold
$null = Caption $cardWNew 'ตั้งชื่อ สุ่ม Seed เลือกโหมดไบโอม แล้วสลับเล่นแยกจากโลกเดิมได้เลย' 14 32 360 18 11.5 $C_MUTED

$null = Caption $cardWNew 'ชื่อโลก:' 14 60 80 26 13 $C_TEXT Bold
$fldWName = Place $cardWNew ([System.Windows.Forms.Panel]::new()) 98 60 276 28
$fldWName.BackColor = $C_INPUT
$txtWmName = Place $fldWName ([System.Windows.Forms.TextBox]::new()) 8 5 260 20
$txtWmName.BorderStyle = 'None'; $txtWmName.BackColor = $C_INPUT; $txtWmName.ForeColor = $C_TEXT; $txtWmName.Font = UiFont 13
$txtWmName.Text = 'โลกผจญภัยใหม่'

$null = Caption $cardWNew 'World Seed:' 14 98 84 26 13 $C_GOLD Bold
$fldWSeed = Place $cardWNew ([System.Windows.Forms.Panel]::new()) 98 98 168 28
$fldWSeed.BackColor = $C_INPUT
$txtWmSeed = Place $fldWSeed ([System.Windows.Forms.TextBox]::new()) 8 5 152 20
$txtWmSeed.BorderStyle = 'None'; $txtWmSeed.BackColor = $C_INPUT; $txtWmSeed.ForeColor = $C_GOLD; $txtWmSeed.Font = UiFont 13 Bold; $txtWmSeed.TextAlign = 'Center'
$txtWmSeed.Text = [string](Get-Random -Minimum 100000 -Maximum 90000000)
$btnWmRandSeed = ActionButton $cardWNew 'สุ่ม Seed' 272 98 102 28 '245044' '32705E' '5EEAD4' 12.5

$null = Caption $cardWNew 'โหมดไบโอม:' 14 138 96 26 12.5 $C_TEXT Bold
$cmbWmBiome = New-DarkCombo $cardWNew 114 138 260 28 12.5
@('0: ปกติ (ตามตัวเกม)', '1: เรียงตามโซน Ring 0–5+ (แนะนำ)', '2: ป่าเขียวและทุ่งหญ้า', '3: แดนมืดและภูเขาไฟ', '4: หิมะและภูเขาสูง') | ForEach-Object { [void]$cmbWmBiome.Items.Add($_) }
$cmbWmBiome.SelectedIndex = 1

$null = Caption $cardWNew 'ความสูงภูเขา:' 14 176 96 26 12.5 $C_TEXT Bold
$cmbWmTerrain = New-DarkCombo $cardWNew 114 176 150 28 12.5
@('75% — ราบเรียบ', '100% — ปกติ', '125% — ภูเขาสูง', '150% — อลังการ') | ForEach-Object { [void]$cmbWmTerrain.Items.Add($_) }
$cmbWmTerrain.SelectedIndex = 1

$null = Caption $cardWNew 'มอนเพิ่ม:' 270 176 58 26 12 $C_TEXT Bold
$numWmMobs = New-DarkNum $cardWNew 328 176 46 28 0 4 1

$chkWmEnable   = New-DarkCheck $cardWNew 'เปิดปรับแต่งการสร้างโลก (EnableWorldGen)' 14 218 360 24 12.5 $C_GOLD Bold
$chkWmEnable.Checked = $true
$chkWmNoOcean  = New-DarkCheck $cardWNew 'ปิดมหาสมุทร (No Ocean — เปลี่ยนน้ำเป็นบก)' 14 246 360 24 12.5 $C_TEXT
$chkWmNoOcean.Checked = $true
$chkWmSpawn    = New-DarkCheck $cardWNew 'ปลดล็อกจุดเกิดทุกไบโอม (UnrestrictedSpawn)' 14 274 360 24 12.5 $C_MINT Bold
$chkWmSpawn.Checked = $true
$chkWmAutoSeed = New-DarkCheck $cardWNew 'สุ่ม Seed ใหม่ทุกครั้งที่เปิดเกม (AutoRandom)' 14 302 360 24 12.5 $C_BLUE

$btnWmCreate = ActionButton $cardWNew 'สร้างโลกใหม่ & สลับไปเล่นทันที' 14 344 360 40 '5EEAD4' '86F5E4' '072B27' 14.5
$null = Caption $cardWNew 'แต่ละโลกใช้ไฟล์ .db ของตัวเอง และเริ่มที่พิกัดปกติ (0,0)' 14 392 360 24 11.5 $C_MUTED

$lblWmStatus = Caption $pnlTab3 '' 22 444 776 22 12.5 $C_MINT

# ==============================================================================
# TAB 4: คู่มือปุ่มลัด & โซน
# ==============================================================================
$cardKeys = New-Card $pnlTab4 20 14 384 348
$null = Caption $cardKeys 'ปุ่มลัดทั้งหมดในเกม' 16 10 350 24 14.5 $C_MINT Bold

$hotkeys = @(
    @('[P]',          'หน้าต่างสเตตัส, แต้มสกิล, 8 เผ่า (ขยับเมาส์ออกจอได้)'),
    @('[L]',          'กระดานเควสประจำวัน & ล่าค่าหัวบอส'),
    @('[U]',          'โรงตีเหล็ก NPC (ยืนใกล้ช่างตีเหล็กในเมือง ≤ 14 บล็อก)'),
    @('[O]',          'ตั้งค่า ThaiRPG, ปุ่มเมาส์ & ดูค่าการสร้างโลกปัจจุบัน'),
    @('[Shift]', 'แตะพุ่ง • ค้างวิ่ง • Ctrl กลิ้ง • Q สกิลอาชีพ • Z/X/C สกิล • V คราฟต์'),
    @('[F2]',         'คู่มือไอเทมภาษาไทย • ชี้ไอเทมดูการ์ดคำอธิบาย'),
    @('[F7]',         'สลับตัวคูณ EXP จากมอน (x1 / x2 / x3 / x5)'),
    @('[Y] / [N]',    'รับหรือปฏิเสธเควสจาก NPC • [F9] ซ่อน/แสดงแถบเควส')
)
$ky = 42
foreach ($hk in $hotkeys) {
    $pill = Caption $cardKeys $hk[0] 16 $ky 108 26 12.5 $C_GOLD Bold 'MiddleCenter'
    $pill.BackColor = $C_INPUT
    $null = Caption $cardKeys $hk[1] 132 $ky 240 32 12.5 $C_TEXT 'Regular' 'TopLeft'
    $ky += 37
}

$cardZones = New-Card $pnlTab4 416 14 384 348
$null = Caption $cardZones 'คำสั่งแชท & ระดับความโหดของโซน (Ring 0–5+)' 16 10 356 24 14.5 $C_GOLD Bold

$chatText = "/world  เปิดหน้าเลือก/สลับโลกทันที  /stats   ดูเลเวล/แต้ม/เผ่า`r`n/quests ดูความคืบหน้าเควส        /zone    ดูโซน & /help"
$lblChat = Caption $cardZones $chatText 16 38 354 44 12.5 $C_MINT 'Regular' 'TopLeft'
$lblChat.BackColor = $C_INPUT

$zoneRows = @(
    @('Ring 0 เขตเริ่มต้น', 'HP +0% • EXP 100% (โซนปลอดภัย Lv.1–15)'),
    @('Ring 1 เขตรอบนอก',   'HP +40% • ATK +22% • EXP 120% • +1 Gem'),
    @('Ring 2 เขตอันตราย',  'HP +85% • ATK +48% • EXP 145% • +2 Gem'),
    @('Ring 3 เขตต้องห้าม', 'HP +140% • ATK +78% • EXP 175% • +3 Gem'),
    @('Ring 4 เขตหายนะ',    'HP +200% • ATK +110% • EXP 210% • +5 Gem'),
    @('Ring 5+ ดินแดนอเวจี','เพิ่มต่อเนื่อง +60% HP / +55% EXP ต่อวง')
)
$zy = 94
foreach ($zr in $zoneRows) {
    $null = Caption $cardZones $zr[0] 12 $zy 124 22 11 $C_GOLD Bold
    $null = Caption $cardZones $zr[1] 136 $zy 242 22 11 $C_TEXT
    $zy += 26
}

$affixSummary = "แถบเลือดบอส & เรดาร์ Mythic:`r`n• แถบ HP บอส + ขีดเตือนคลั่ง 40% ด้านบนจอเมื่อเข้าใกล้บอส (≤70 บล็อก)`r`n• เรดาร์ชี้ทิศและระยะมอน Mythic อัตโนมัติ (≤85 บล็อก)"
$null = Caption $cardZones $affixSummary 16 268 354 72 12 $C_MUTED 'Regular' 'TopLeft'

$cardTools = New-Card $pnlTab4 20 374 780 86
$null = Caption $cardTools 'เครื่องมือ & ไฟล์บันทึกระบบ' 16 10 300 22 14 $C_MINT Bold
$btnOpenGame   = ActionButton $cardTools 'เปิดโฟลเดอร์เกม' 16 38 178 34 '243752' '334D70' 'FFFFFF' 13.5
$btnOpenLpLog  = ActionButton $cardTools 'เปิด LevelPoints.log' 206 38 182 34 '243752' '334D70' '5EEAD4' 13.5
$btnOpenThLog  = ActionButton $cardTools 'เปิด thai_log.txt' 400 38 176 34 '243752' '334D70' 'C4D4E8' 13.5
$btnEditRet    = ActionButton $cardTools 'แก้คำแปล Retouch' 588 38 176 34 '243752' '334D70' 'C4D4E8' 13.5

# ==============================================================================
# Global Footer (628..668)
# ==============================================================================
$footer = Place $form ([System.Windows.Forms.Panel]::new()) 0 628 820 40
$footer.BackColor = $C_TABBAR
$footTop = Place $footer ([System.Windows.Forms.Panel]::new()) 0 0 820 1
$footTop.BackColor = $C_CARD_BD
$null = Caption $footer 'Cube World ThaiRPG Overhaul v4.1.0.0  •  เซฟเกมและแต้มตัวละครปลอดภัย ไม่ถูกลบเมื่ออัปเดตหรือถอนม็อด' 20 8 630 24 12.5 $C_MUTED
$lnkFooterGame = Place $footer ([System.Windows.Forms.LinkLabel]::new()) 660 10 140 22
$lnkFooterGame.Text = 'เปิดโฟลเดอร์เกม'
$lnkFooterGame.TextAlign = 'MiddleRight'
$lnkFooterGame.Font = UiFont 12.5 Bold
$lnkFooterGame.LinkColor = $C_MINT
$lnkFooterGame.ActiveLinkColor = $C_GOLD
$lnkFooterGame.LinkBehavior = 'HoverUnderline'

# ==============================================================================
# Logic & Event Handlers
# ==============================================================================
function Write-Log([string]$msg) {
    $ts = (Get-Date).ToString('HH:mm:ss')
    $txtLog.AppendText("[$ts] $msg`r`n")
}

function Select-BindCombo($cb, [string]$code) {
    $upper = if ($code) { $code.Trim().ToUpperInvariant() } else { 'NONE' }
    for ($i = 0; $i -lt $cb.Items.Count; $i++) {
        $itemStr = [string]$cb.Items[$i]
        $prefix = ($itemStr -split '\s+—\s+')[0].Trim().ToUpperInvariant()
        if ($prefix -eq $upper) {
            $cb.SelectedIndex = $i
            return
        }
    }
    # Preserve custom single-key user binding from INI
    $idx = $cb.Items.Add("$upper — กำหนดเอง ($upper)")
    $cb.SelectedIndex = $idx
}

function Get-BindComboCode($cb) {
    if ($cb.SelectedIndex -lt 0) { return 'NONE' }
    $itemStr = [string]$cb.SelectedItem
    return (($itemStr -split '\s+—\s+')[0].Trim().ToUpperInvariant())
}

function Load-IniToForm {
    $g = $txtDir.Text.Trim()
    $ini = if ($g) { Join-Path $g 'Mods\LevelPoints.ini' } else { '' }
    $hasIni = $ini -and (Test-Path -LiteralPath $ini)

    $chkIniRegion.Checked = ((Get-IniValue $ini 'Settings' 'RegionUnlock' '1') -ne '0')
    $chkIniZones.Checked  = ((Get-IniValue $ini 'Zones' 'EnableZones' '1') -ne '0')
    $chkIniAffix.Checked  = ((Get-IniValue $ini 'Monsters' 'EnableAffixes' '1') -ne '0')
    $chkIniEnrage.Checked = ((Get-IniValue $ini 'Monsters' 'EnableBossEnrage' '1') -ne '0')
    $chkIniHud.Checked    = ((Get-IniValue $ini 'Settings' 'ShowHud' '1') -ne '0')
    $chkIniTrack.Checked  = ((Get-IniValue $ini 'Settings' 'ShowTracker' '1') -ne '0')

    $mult = Get-IniValue $ini 'Settings' 'KillMultiplier' '2'
    $cmbIniExp.SelectedIndex = switch ($mult) { '1' { 0 } '3' { 2 } '5' { 3 } default { 1 } }

    $vElite  = 11; [void][int]::TryParse((Get-IniValue $ini 'Monsters' 'EliteChance' '11'), [ref]$vElite)
    $vChamp  = 4;  [void][int]::TryParse((Get-IniValue $ini 'Monsters' 'ChampionChance' '4'), [ref]$vChamp)
    $vMythic = 1;  [void][int]::TryParse((Get-IniValue $ini 'Monsters' 'MythicChance' '1'), [ref]$vMythic)
    $vEnrage = 40; [void][int]::TryParse((Get-IniValue $ini 'Monsters' 'BossEnrageHpPct' '40'), [ref]$vEnrage)

    $numElite.Value  = [Math]::Max($numElite.Minimum, [Math]::Min($numElite.Maximum, $vElite))
    $numChamp.Value  = [Math]::Max($numChamp.Minimum, [Math]::Min($numChamp.Maximum, $vChamp))
    $numMythic.Value = [Math]::Max($numMythic.Minimum, [Math]::Min($numMythic.Maximum, $vMythic))
    $numEnrage.Value = [Math]::Max($numEnrage.Minimum, [Math]::Min($numEnrage.Maximum, $vEnrage))

    Select-BindCombo $cmbM3 (Get-IniValue $ini 'Controls' 'Mouse3' 'NONE')
    Select-BindCombo $cmbM4 (Get-IniValue $ini 'Controls' 'Mouse4' '1')
    Select-BindCombo $cmbM5 (Get-IniValue $ini 'Controls' 'Mouse5' 'DASH')

    $chkWgEnable.Checked   = ((Get-IniValue $ini 'WorldGen' 'EnableWorldGen' '0') -ne '0')
    $chkWgNoOcean.Checked  = ((Get-IniValue $ini 'WorldGen' 'NoOcean' '0') -ne '0')
    $chkWgSpawn.Checked    = ((Get-IniValue $ini 'WorldGen' 'UnrestrictedSpawn' '0') -ne '0')
    $chkWgAutoSeed.Checked = ((Get-IniValue $ini 'WorldGen' 'AutoRandomSeed' '0') -ne '0')
    $vBiome = 0; [void][int]::TryParse((Get-IniValue $ini 'WorldGen' 'BiomeMode' '0'), [ref]$vBiome)
    $cmbWgBiome.SelectedIndex = [Math]::Max(0, [Math]::Min(4, $vBiome))
    $vTerr = 100; [void][int]::TryParse((Get-IniValue $ini 'WorldGen' 'TerrainScalePct' '100'), [ref]$vTerr)
    $cmbWgTerrain.SelectedIndex = if ($vTerr -le 85) { 0 } elseif ($vTerr -le 112) { 1 } elseif ($vTerr -le 137) { 2 } else { 3 }
    $vMobs = 0; [void][int]::TryParse((Get-IniValue $ini 'WorldGen' 'ExtraMobSpawns' '0'), [ref]$vMobs)
    $numWgMobs.Value = [Math]::Max(0, [Math]::Min(4, $vMobs))
    $vSeed = 0; [void][int]::TryParse((Get-IniValue $ini 'WorldGen' 'WorldSeed' '0'), [ref]$vSeed)
    if ($vSeed -lt 0) { $vSeed = 0 }
    $txtWgSeed.Text = [string]$vSeed

    if ($hasIni) {
        $lblIniStatus.ForeColor = $C_MUTED
        $lblIniStatus.Text = "โหลดค่าปัจจุบันจาก $ini แล้ว"
    } else {
        $lblIniStatus.ForeColor = $C_GOLD
        $lblIniStatus.Text = 'ยังไม่พบไฟล์ LevelPoints.ini — แสดงค่าเริ่มต้น v4.1.0.0 (กดบันทึกเพื่อสร้างไฟล์ได้เลย)'
    }
}

function Refresh-WorldsList {
    $lstWorlds.Items.Clear()
    $g = $txtDir.Text.Trim()
    if (-not $g -or -not (Test-Path -LiteralPath (Join-Path $g 'cubeworld.exe'))) {
        $lblWmStatus.ForeColor = $C_GOLD
        $lblWmStatus.Text = 'กรุณาเลือกโฟลเดอร์เกม Cube World ในแท็บ 1 ก่อนจัดการโลก'
        return
    }
    $reg = Load-WorldRegistry $g
    $wDir = Get-WorldsDir $g
    $biomeNames = @('ปกติ', 'Ring RPG', 'ป่าเขียว', 'แดนมืด/ไฟ', 'หิมะ/ภูเขา')
    $selIdx = 0
    for ($i = 0; $i -lt $reg.worlds.Count; $i++) {
        $w = $reg.worlds[$i]
        $isAct = ($w.id -eq $reg.activeId)
        if ($isAct) { $selIdx = $i }
        $dbPath = if ($isAct) { Join-Path $g 'Save\world.db' } else { Join-Path $wDir ($w.id + '.db') }
        $cellTxt = if (Test-Path -LiteralPath $dbPath) { 'มีไฟล์โลก .db' } else { 'โลกใหม่ รอสร้างตอนเข้าเกม' }
        $bIdx = [Math]::Max(0, [Math]::Min(4, [int]$w.biomeMode))
        $seedTxt = if ([int]$w.seed -gt 0) { "Seed $($w.seed)" } else { 'Seed เดิม' }
        $star = if ($isAct) { '★ ' } else { '   ' }
        $title = $star + $w.name
        $meta  = "$seedTxt • $($biomeNames[$bIdx]) • ภูเขา $($w.terrainScalePct)% • $cellTxt"
        [void]$lstWorlds.Items.Add([PSCustomObject]@{ Id = $w.id; Title = $title; Meta = $meta; IsActive = $isAct; Profile = $w })
    }
    if ($lstWorlds.Items.Count -gt 0) { $lstWorlds.SelectedIndex = $selIdx }
    $lblWmStatus.ForeColor = $C_MUTED
    $lblWmStatus.Text = "พบทั้งหมด $($reg.worlds.Count) โลก • โลกที่ใช้งานอยู่จะมีเครื่องหมาย ★"
}

function Switch-Tab([int]$idx) {
    $pnlTab1.Visible = ($idx -eq 1)
    $pnlTab2.Visible = ($idx -eq 2)
    $pnlTab3.Visible = ($idx -eq 3)
    $pnlTab4.Visible = ($idx -eq 4)

    $btnTab1.ForeColor = if ($idx -eq 1) { $C_MINT } else { $C_MUTED }
    $btnTab2.ForeColor = if ($idx -eq 2) { $C_MINT } else { $C_MUTED }
    $btnTab3.ForeColor = if ($idx -eq 3) { $C_MINT } else { $C_MUTED }
    $btnTab4.ForeColor = if ($idx -eq 4) { $C_MINT } else { $C_MUTED }

    if ($idx -eq 1) { $tabIndicator.SetBounds(20, 40, 190, 3) }
    elseif ($idx -eq 2) { $tabIndicator.SetBounds(214, 40, 190, 3); Load-IniToForm }
    elseif ($idx -eq 3) { $tabIndicator.SetBounds(408, 40, 190, 3); Refresh-WorldsList }
    else { $tabIndicator.SetBounds(602, 40, 198, 3) }
}

$btnTab1.Add_Click({ Switch-Tab 1 })
$btnTab2.Add_Click({ Switch-Tab 2 })
$btnTab3.Add_Click({ Switch-Tab 3 })
$btnTab4.Add_Click({ Switch-Tab 4 })

function Update-Status {
    $g = $txtDir.Text.Trim()
    if (-not $g -or -not (Test-Path -LiteralPath (Join-Path $g 'cubeworld.exe'))) {
        $lblDot1.ForeColor = $C_RED
        $lblStatus1.Text = 'ไม่พบ cubeworld.exe ในโฟลเดอร์นี้ กรุณากด "เลือกโฟลเดอร์"'
        $lblDot2.ForeColor = $C_MUTED
        $lblStatus2.Text = 'Mod Loader: -'
        $btnInstall.Enabled = $false
        $btnPlay.Enabled = $false
        $btnUninstall.Enabled = $false
        $btnApplyFont.Enabled = $false
        $btnSaveIni.Enabled = $false
        return
    }

    $hasThai    = Test-Path -LiteralPath (Join-Path $g 'Mods\ThaiMod.dll')
    $hasRpg     = Test-Path -LiteralPath (Join-Path $g 'Mods\LevelPoints.dll')
    $hasItem    = Test-Path -LiteralPath (Join-Path $g 'Mods\ItemDetails.dll')
    $hasRetouch = Test-Path -LiteralPath (Join-Path $g 'CubeWorldRetouch.fip')
    $hasRetDis  = Test-Path -LiteralPath (Join-Path $g 'CubeWorldRetouch.fip.disabled')
    $hasCML     = Test-Path -LiteralPath (Join-Path $g 'CubeModLoader.fip')

    $installed = New-Object System.Collections.Generic.List[string]
    if ($hasThai) { $installed.Add('ThaiMod') }
    if ($hasRpg)  { $installed.Add('ThaiRPG 4.1.0.0') }
    if ($hasItem) { $installed.Add('ItemDetails') }

    if ($installed.Count -gt 0) {
        $lblDot1.ForeColor = $C_GREEN
        $lblStatus1.Text = 'ติดตั้งแล้ว: ' + ($installed -join '  •  ')
    } else {
        $lblDot1.ForeColor = $C_GOLD
        $lblStatus1.Text = 'พบเกม Cube World แล้ว  •  พร้อมติดตั้งม็อด'
    }

    if ($hasRetouch -and $hasCML) {
        $lblDot2.ForeColor = $C_GOLD
        $lblStatus2.Text = 'พบตัวโหลดซ้อนกัน (CML + Retouch)  •  แนะนำกดติดตั้งเพื่อจัดระเบียบอัตโนมัติ'
    } elseif ($hasCML) {
        $lblDot2.ForeColor = $C_BLUE
        $retNote = if ($hasRetDis) { ' (Retouch ถูกพักไว้เป็น .disabled)' } else { '' }
        $lblStatus2.Text = "Mod Loader: CubeModLoader 7.3 พร้อมใช้งาน$retNote"
    } elseif ($hasRetouch) {
        $lblDot2.ForeColor = $C_BLUE
        $lblStatus2.Text = 'Mod Loader: Cube World Retouch 1.0 (โหมดร่วมกับ Retouch)'
    } else {
        $lblDot2.ForeColor = $C_GOLD
        $lblStatus2.Text = 'Mod Loader: ยังไม่ได้ติดตั้ง (ระบบจะติดตั้ง CubeModLoader 7.3 ให้อัตโนมัติ)'
    }

    $btnInstall.Enabled = $true
    $btnInstall.Text = if ($installed.Count -gt 0) { 'อัปเดต / ติดตั้งม็อด' } else { 'ติดตั้งม็อดทั้งหมด' }
    $btnPlay.Enabled = $true
    $btnApplyFont.Enabled = ($script:FontList.Count -gt 0)
    $btnSaveIni.Enabled = $true
    $btnUninstall.Enabled = ($installed.Count -gt 0) -or (Test-Path -LiteralPath (Join-Path (Get-GameBackupDir $g) 'dict_en.xml')) -or (Test-Path -LiteralPath (Join-Path $script:BakDir 'dict_en.xml'))
}

function Get-SelectedFontItem {
    if ($script:FontList.Count -eq 0) { return $null }
    $idx = $cmbFont.SelectedIndex
    if ($idx -lt 0 -or $idx -ge $script:FontList.Count) { $idx = 0 }
    return $script:FontList[$idx]
}

$btnBrowse.Add_Click({
    $dlg = New-Object System.Windows.Forms.FolderBrowserDialog
    $dlg.Description = 'เลือกโฟลเดอร์เกม Cube World (ที่มี cubeworld.exe)'
    if ($txtDir.Text -and (Test-Path -LiteralPath $txtDir.Text)) { $dlg.SelectedPath = $txtDir.Text }
    if ($dlg.ShowDialog() -eq 'OK') {
        $txtDir.Text = $dlg.SelectedPath
        Update-Status
    }
})

$txtDir.Add_TextChanged({ Update-Status })

$btnApplyFont.Add_Click({
    $g = $txtDir.Text.Trim()
    try {
        if (Get-Process -Name cubeworld -ErrorAction SilentlyContinue) { throw 'กรุณาปิดเกม Cube World ก่อนเปลี่ยนฟอนต์' }
        if (-not $g -or -not (Test-Path -LiteralPath (Join-Path $g 'cubeworld.exe'))) { throw 'ไม่พบ cubeworld.exe' }
        $fontItem = Get-SelectedFontItem
        if (-not $fontItem -or -not (Test-Path -LiteralPath $fontItem.Path)) { throw 'ไม่พบไฟล์ฟอนต์ที่เลือก' }

        Install-BackupOriginals $g { param($m) Write-Log $m }
        Copy-Item -LiteralPath $fontItem.Path -Destination (Join-Path $g 'resource1.dat') -Force
        Copy-Item -LiteralPath $fontItem.Path -Destination (Join-Path $g 'resource2.dat') -Force
        $tmDir = Join-Path $g 'Mods\ThaiMod'
        if (Test-Path -LiteralPath $tmDir) {
            Copy-Item -LiteralPath $fontItem.Path -Destination (Join-Path $tmDir 'font.ttf') -Force
        }
        Write-Log "เปลี่ยนฟอนต์เป็น $($fontItem.Label) เรียบร้อยแล้ว!"
        [System.Windows.Forms.MessageBox]::Show(
            "เปลี่ยนฟอนต์เกมเป็น $($fontItem.Label) เรียบร้อยแล้ว",
            'เปลี่ยนฟอนต์สำเร็จ',
            [System.Windows.Forms.MessageBoxButtons]::OK,
            [System.Windows.Forms.MessageBoxIcon]::Information
        ) | Out-Null
    } catch {
        Write-Log "[ผิดพลาด] $($_.Exception.Message)"
        [System.Windows.Forms.MessageBox]::Show($_.Exception.Message, 'เปลี่ยนฟอนต์ไม่สำเร็จ', 'OK', 'Error') | Out-Null
    }
})

$btnInstall.Add_Click({
    $g = $txtDir.Text.Trim()
    try {
        $txtLog.Clear()
        if (Get-Process -Name cubeworld -ErrorAction SilentlyContinue) { throw 'กรุณาปิดเกม Cube World ก่อนดำเนินการ' }
        if (-not $g -or -not (Test-Path -LiteralPath (Join-Path $g 'cubeworld.exe'))) { throw 'ไม่พบ cubeworld.exe ในโฟลเดอร์ที่เลือก' }
        if (-not $chkThai.Checked -and -not $chkRpg.Checked -and -not $chkItem.Checked) {
            throw 'กรุณาเลือกอย่างน้อย 1 ม็อดที่จะติดตั้ง'
        }

        if ($chkRpg.Checked) {
            $exeHash = (Get-FileHash -LiteralPath (Join-Path $g 'cubeworld.exe') -Algorithm SHA256).Hash
            if ($exeHash -ne $script:ExpectedExeHash) {
                throw 'ไฟล์ cubeworld.exe เป็นคนละเวอร์ชันกับ Steam Release ที่ ThaiRPG 4.1.0.0 รองรับ'
            }
        }

        Install-BackupOriginals $g { param($m) Write-Log $m }
        $modsDir = Join-Path $g 'Mods'
        New-Item -ItemType Directory -Force -Path $modsDir | Out-Null

        # --- Loader Setup ---
        $cmlSrc = Join-Path $script:LpDir 'CubeModLoader.fip'
        if (-not (Test-Path -LiteralPath $cmlSrc)) { $cmlSrc = Join-Path $script:ModDir 'CubeModLoader.fip' }
        $cmlDst = Join-Path $g 'CubeModLoader.fip'
        $retDst = Join-Path $g 'CubeWorldRetouch.fip'
        $retDis = Join-Path $g 'CubeWorldRetouch.fip.disabled'

        $gameBak = Get-GameBackupDir $g
        if ($cmbLoader.SelectedIndex -eq 0) {
            # Full ThaiRPG mode -> CML 7.3, safely park Retouch if present
            if (Test-Path -LiteralPath $retDst) {
                $retBak = Join-Path $gameBak 'CubeWorldRetouch.fip'
                if (-not (Test-Path -LiteralPath $retBak)) { Copy-Item -LiteralPath $retDst -Destination $retBak -Force }
                Move-Item -LiteralPath $retDst -Destination $retDis -Force
                Write-Log 'พัก CubeWorldRetouch.fip เป็น .disabled เพื่อใช้ชุด ThaiRPG เต็มระบบ'
            }
            if ((Test-Path -LiteralPath $cmlDst) -and ($script:AllowedCmlHashes -notcontains (Get-FileHash -LiteralPath $cmlDst -Algorithm SHA256).Hash)) {
                Copy-Item -LiteralPath $cmlDst -Destination (Join-Path $gameBak 'CubeModLoader.fip.old') -Force
            }
            Copy-Item -LiteralPath $cmlSrc -Destination $cmlDst -Force
            Write-Log 'ติดตั้งตัวโหลด CubeModLoader 7.3 (Silent Mode — เข้าเกมเลยไม่เด้งถามป๊อปอัป) เรียบร้อยแล้ว'
        } else {
            # Retouch compatible mode
            if (-not (Test-Path -LiteralPath $retDst) -and (Test-Path -LiteralPath $retDis)) {
                Move-Item -LiteralPath $retDis -Destination $retDst -Force
                Write-Log 'กู้คืน CubeWorldRetouch.fip จาก .disabled แล้ว'
            }
            if (Test-Path -LiteralPath $retDst) {
                if (Test-Path -LiteralPath $cmlDst) {
                    Remove-Item -LiteralPath $cmlDst -Force
                    Write-Log 'ลบ CubeModLoader.fip ออกเพื่อไม่ให้ชนกับ Retouch'
                }
                Write-Log 'ใช้ตัวโหลด CubeWorldRetouch.fip ร่วมกับม็อด'
            } else {
                Copy-Item -LiteralPath $cmlSrc -Destination $cmlDst -Force
                Write-Log 'ไม่พบ Retouch ในโฟลเดอร์เกม -> ใช้ CubeModLoader 7.3 แทน'
            }
        }

        $modStates = @{}
        $installedNames = New-Object System.Collections.Generic.List[string]

        # --- 1. ThaiMod ---
        if ($chkThai.Checked) {
            $fontItem = Get-SelectedFontItem
            if (-not $fontItem -or -not (Test-Path -LiteralPath $fontItem.Path)) { throw 'ไม่พบไฟล์ฟอนต์ภาษาไทย' }

            Copy-Item -LiteralPath (Join-Path $script:ModDir 'dict_en.xml') -Destination (Join-Path $g 'dict_en.xml') -Force
            Copy-Item -LiteralPath $fontItem.Path -Destination (Join-Path $g 'resource1.dat') -Force
            Copy-Item -LiteralPath $fontItem.Path -Destination (Join-Path $g 'resource2.dat') -Force
            $logoSrc = Join-Path $script:ModDir 'logo.bmp'
            if (Test-Path -LiteralPath $logoSrc) { Copy-Item -LiteralPath $logoSrc -Destination (Join-Path $g 'logo.bmp') -Force }

            $tmDir = Join-Path $modsDir 'ThaiMod'
            New-Item -ItemType Directory -Force -Path $tmDir | Out-Null
            Copy-Item -LiteralPath (Join-Path $script:ModDir 'Mods\ThaiMod.dll') -Destination (Join-Path $modsDir 'ThaiMod.dll') -Force
            Copy-Item -LiteralPath (Join-Path $script:ModDir 'Mods\ThaiMod\ui_th.txt') -Destination (Join-Path $tmDir 'ui_th.txt') -Force
            Copy-Item -LiteralPath (Join-Path $script:ModDir 'Mods\ThaiMod\retouch_th.txt') -Destination (Join-Path $tmDir 'retouch_th.txt') -Force
            Copy-Item -LiteralPath $fontItem.Path -Destination (Join-Path $tmDir 'font.ttf') -Force

            if (Test-Path -LiteralPath $retDst) {
                Update-RetouchDictionary $g $gameBak $script:ModDir { param($m) Write-Log $m }
            }
            $modStates['Mods\ThaiMod.dll'] = $true
            $installedNames.Add('ม็อดภาษาไทย')
            Write-Log "ติดตั้ง ThaiMod.dll, dict_en.xml และฟอนต์ $($fontItem.Label) แล้ว"
        }

        # --- 2. ThaiRPG Overhaul v4.1.0.0 (LevelPoints.dll + ThaiRPG-Swap.exe) ---
        if ($chkRpg.Checked) {
            $lpSrc = Join-Path $script:LpDir 'LevelPoints.dll'
            if (-not (Test-Path -LiteralPath $lpSrc)) { throw "ไม่พบไฟล์ $lpSrc" }
            $swapSrc = Join-Path $script:LpDir 'ThaiRPG-Swap.exe'
            if (-not (Test-Path -LiteralPath $swapSrc)) { throw "ไม่พบไฟล์ $swapSrc" }
            $lpDst = Join-Path $modsDir 'LevelPoints.dll'
            if (Test-Path -LiteralPath $lpDst) { Copy-Item -LiteralPath $lpDst -Destination ($lpDst + '.bak') -Force }
            & (Join-Path $script:LpDir 'ModernControls.ps1') -GameDir $g
            Copy-Item -LiteralPath $lpSrc -Destination $lpDst -Force
            Copy-Item -LiteralPath $swapSrc -Destination (Join-Path $modsDir 'ThaiRPG-Swap.exe') -Force
            $modStates['Mods\LevelPoints.dll'] = $true
            $installedNames.Add('ThaiRPG Overhaul 4.1.0.0')
            Write-Log 'ติดตั้ง ThaiRPG Overhaul v4.1.0.0 (Mods\LevelPoints.dll + ThaiRPG-Swap.exe) แล้ว'
        }

        # --- 3. ItemDetails [F2] ---
        if ($chkItem.Checked) {
            $idDllSrc = Join-Path $script:ModDir 'Mods\ItemDetails.dll'
            if (-not (Test-Path -LiteralPath $idDllSrc)) { throw "ไม่พบไฟล์ $idDllSrc" }
            Copy-Item -LiteralPath $idDllSrc -Destination (Join-Path $modsDir 'ItemDetails.dll') -Force
            $idDataDir = Join-Path $modsDir 'ItemDetails'
            New-Item -ItemType Directory -Force -Path $idDataDir | Out-Null
            $tsvSrc = Join-Path $script:ItemDataDir 'items-th.tsv'
            if (Test-Path -LiteralPath $tsvSrc) {
                Copy-Item -LiteralPath $tsvSrc -Destination (Join-Path $idDataDir 'items-th.tsv') -Force
            }
            $modStates['Mods\ItemDetails.dll'] = $true
            $installedNames.Add('ItemDetails [F2]')
            Write-Log 'ติดตั้ง ItemDetails.dll และฐานข้อมูลไอเทมภาษาไทย (items-th.tsv) แล้ว'
        }

        Set-ModsSettingsCwb $g $modStates @()
        Write-Log 'อัปเดต mods-settings.cwb เรียบร้อยแล้ว'

        $summary = "ติดตั้งสำเร็จ: $($installedNames -join ', ')`n`nเข้าเกมแล้วกด:`n• [P] สเตตัส & 8 เผ่า   • [L] กระดานเควส   • [U] โรงตีเหล็ก NPC   • [O] ตั้งค่า & สร้างโลก   • [F2] ดูไอเทม"
        Write-Log '[สำเร็จ] พร้อมเข้าเล่น Cube World ThaiRPG Overhaul v4.1.0.0 แล้ว!'
        Update-Status
        [System.Windows.Forms.MessageBox]::Show($summary, 'ติดตั้งสำเร็จ', 'OK', 'Information') | Out-Null
    } catch {
        Write-Log "[ผิดพลาด] $($_.Exception.Message)"
        [System.Windows.Forms.MessageBox]::Show(
            "ติดตั้งไม่สำเร็จ:`n$($_.Exception.Message)`n`n(หากเกมเปิดอยู่ให้ปิดเกมก่อน หรือคลิกขวา Setup-ThaiRPG.bat -> Run as administrator)",
            'เกิดข้อผิดพลาด', 'OK', 'Error'
        ) | Out-Null
    }
})

$btnUninstall.Add_Click({
    $g = $txtDir.Text.Trim()
    $ans = [System.Windows.Forms.MessageBox]::Show(
        "ต้องการถอนม็อดทั้งหมด (ThaiMod, ThaiRPG 4.1.0.0, ItemDetails) และคืนค่าไฟล์เกมต้นฉบับใช่ไหม?`n`n• เซฟเกม (Save\) จะไม่ถูกลบ`n• ข้อมูลเลเวลและแต้มตัวละคร (Mods\LevelPoints.ini) จะยังถูกเก็บไว้",
        'ยืนยันการถอนการติดตั้ง',
        [System.Windows.Forms.MessageBoxButtons]::YesNo,
        [System.Windows.Forms.MessageBoxIcon]::Question
    )
    if ($ans -ne 'Yes') { return }

    try {
        $txtLog.Clear()
        if (Get-Process -Name cubeworld -ErrorAction SilentlyContinue) { throw 'กรุณาปิดเกม Cube World ก่อนดำเนินการ' }
        if (-not $g -or -not (Test-Path -LiteralPath (Join-Path $g 'cubeworld.exe'))) { throw 'ไม่พบ cubeworld.exe' }

        $gameBak = Get-GameBackupDir $g
        foreach ($bf in @('dict_en.xml', 'resource1.dat', 'resource2.dat', 'logo.bmp')) {
            $bak = Join-Path $gameBak $bf
            if (-not (Test-Path -LiteralPath $bak)) { $bak = Join-Path $script:BakDir $bf }
            if (Test-Path -LiteralPath $bak) {
                Copy-Item -LiteralPath $bak -Destination (Join-Path $g $bf) -Force
                Write-Log "คืนค่าไฟล์ต้นฉบับ: $bf"
            }
        }
        $savedDict  = Join-Path $gameBak 'retouch-dict_en.xml'
        if (-not (Test-Path -LiteralPath $savedDict)) { $savedDict = Join-Path $script:BakDir 'retouch-dict_en.xml' }
        $targetDict = Join-Path $g 'Mods\CubeWorldRetouch\dict_en.xml'
        if ((Test-Path -LiteralPath $savedDict) -and (Test-Path -LiteralPath $targetDict)) {
            Copy-Item -LiteralPath $savedDict -Destination $targetDict -Force
            Write-Log 'คืนค่า dict_en.xml ของ Retouch แล้ว'
        }
        if (Test-Path -LiteralPath $gameBak) {
            Remove-Item -LiteralPath $gameBak -Recurse -Force -ErrorAction SilentlyContinue
        }

        & (Join-Path $script:LpDir 'ModernControls.ps1') -GameDir $g -Restore
        foreach ($rel in @('Mods\ThaiMod.dll', 'Mods\LevelPoints.dll', 'Mods\ThaiRPG-Swap.exe', 'Mods\ItemDetails.dll')) {
            $p = Join-Path $g $rel
            if (Test-Path -LiteralPath $p) {
                Remove-Item -LiteralPath $p -Force
                Write-Log "ลบ $rel แล้ว"
            }
        }
        foreach ($relDir in @('Mods\ThaiMod', 'Mods\ItemDetails')) {
            $d = Join-Path $g $relDir
            if (Test-Path -LiteralPath $d) {
                Remove-Item -LiteralPath $d -Recurse -Force
                Write-Log "ลบโฟลเดอร์ $relDir\ แล้ว"
            }
        }

        Set-ModsSettingsCwb $g @{} @('Mods\ThaiMod.dll', 'Mods\LevelPoints.dll', 'Mods\ItemDetails.dll')

        $cml = Join-Path $g 'CubeModLoader.fip'
        $remainingDlls = Get-ChildItem -LiteralPath (Join-Path $g 'Mods') -Filter '*.dll' -ErrorAction SilentlyContinue
        if ((Test-Path -LiteralPath $cml) -and (-not $remainingDlls)) {
            Remove-Item -LiteralPath $cml -Force
            Write-Log 'ลบ CubeModLoader.fip แล้ว (ไม่เหลือม็อดอื่น)'
        }

        if (Test-Path -LiteralPath (Join-Path $g 'CubeWorldRetouch.fip.disabled')) {
            Write-Log 'หมายเหตุ: พบ CubeWorldRetouch.fip.disabled (หากต้องการกลับไปใช้ Retouch ให้เปลี่ยนชื่อเอา .disabled ออก)'
        }
        Write-Log '[สำเร็จ] ถอนการติดตั้งและคืนค่าไฟล์ต้นฉบับเรียบร้อยแล้ว (เก็บ LevelPoints.ini และเซฟไว้)'
        Update-Status
        [System.Windows.Forms.MessageBox]::Show('ถอนการติดตั้งเรียบร้อยแล้ว (เซฟเกมและ LevelPoints.ini ยังคงอยู่)', 'ถอนการติดตั้งสำเร็จ', 'OK', 'Information') | Out-Null
    } catch {
        Write-Log "[ผิดพลาด] $($_.Exception.Message)"
        [System.Windows.Forms.MessageBox]::Show($_.Exception.Message, 'ถอนการติดตั้งไม่สำเร็จ', 'OK', 'Error') | Out-Null
    }
})

$btnPlay.Add_Click({
    Start-Process 'steam://rungameid/1128000'
    Write-Log 'กำลังเปิด Cube World ผ่าน Steam...'
})

# --- Tab 2 Handlers ---
$btnSaveIni.Add_Click({
    $g = $txtDir.Text.Trim()
    try {
        if (-not $g -or -not (Test-Path -LiteralPath (Join-Path $g 'cubeworld.exe'))) {
            throw 'ไม่พบโฟลเดอร์เกม Cube World (กรุณาเลือกโฟลเดอร์ในแท็บ 1 ก่อน)'
        }
        $ini = Join-Path $g 'Mods\LevelPoints.ini'
        $multVal = switch ($cmbIniExp.SelectedIndex) { 0 { '1' } 2 { '3' } 3 { '5' } default { '2' } }

        Set-IniValue $ini 'Settings' 'RegionUnlock'   (if ($chkIniRegion.Checked) { '1' } else { '0' })
        Set-IniValue $ini 'Settings' 'ShowHud'        (if ($chkIniHud.Checked)    { '1' } else { '0' })
        Set-IniValue $ini 'Settings' 'ShowTracker'    (if ($chkIniTrack.Checked)  { '1' } else { '0' })
        Set-IniValue $ini 'Settings' 'KillMultiplier' $multVal

        Set-IniValue $ini 'Zones'    'EnableZones'      (if ($chkIniZones.Checked)  { '1' } else { '0' })
        Set-IniValue $ini 'Monsters' 'EnableAffixes'    (if ($chkIniAffix.Checked)  { '1' } else { '0' })
        Set-IniValue $ini 'Monsters' 'EnableBossEnrage' (if ($chkIniEnrage.Checked) { '1' } else { '0' })
        Set-IniValue $ini 'Monsters' 'EliteChance'      ([string][int]$numElite.Value)
        Set-IniValue $ini 'Monsters' 'ChampionChance'   ([string][int]$numChamp.Value)
        Set-IniValue $ini 'Monsters' 'MythicChance'     ([string][int]$numMythic.Value)
        Set-IniValue $ini 'Monsters' 'BossEnrageHpPct'  ([string][int]$numEnrage.Value)

        Set-IniValue $ini 'Controls' 'Mouse3' (Get-BindComboCode $cmbM3)
        Set-IniValue $ini 'Controls' 'Mouse4' (Get-BindComboCode $cmbM4)
        Set-IniValue $ini 'Controls' 'Mouse5' (Get-BindComboCode $cmbM5)

        $terrPct = switch ($cmbWgTerrain.SelectedIndex) { 0 { '75' } 2 { '125' } 3 { '150' } default { '100' } }
        $seedVal = 0; [void][int]::TryParse($txtWgSeed.Text.Trim(), [ref]$seedVal)
        if ($seedVal -lt 0) { $seedVal = 0 }
        if ($seedVal -gt 999999999) { $seedVal = 999999999 }
        $txtWgSeed.Text = [string]$seedVal
        $vWgEn = if ($chkWgEnable.Checked)   { '1' } else { '0' }
        $vWgNo = if ($chkWgNoOcean.Checked)  { '1' } else { '0' }
        $vWgSp = if ($chkWgSpawn.Checked)    { '1' } else { '0' }
        $vWgAu = if ($chkWgAutoSeed.Checked) { '1' } else { '0' }
        Set-IniValue $ini 'WorldGen' 'EnableWorldGen'    $vWgEn
        Set-IniValue $ini 'WorldGen' 'NoOcean'           $vWgNo
        Set-IniValue $ini 'WorldGen' 'UnrestrictedSpawn' $vWgSp
        Set-IniValue $ini 'WorldGen' 'AutoRandomSeed'    $vWgAu
        Set-IniValue $ini 'WorldGen' 'BiomeMode'       ([string][Math]::Max(0, $cmbWgBiome.SelectedIndex))
        Set-IniValue $ini 'WorldGen' 'TerrainScalePct' $terrPct
        Set-IniValue $ini 'WorldGen' 'ExtraMobSpawns'  ([string][int]$numWgMobs.Value)
        Set-IniValue $ini 'WorldGen' 'WorldSeed'       ([string]$seedVal)

        $ts = (Get-Date).ToString('HH:mm:ss')
        $lblIniStatus.ForeColor = $C_GREEN
        $lblIniStatus.Text = "[$ts] บันทึกการตั้งค่าลง Mods\LevelPoints.ini เรียบร้อยแล้ว! (เริ่มเกมใหม่เพื่อให้ค่ามีผล)"
        Write-Log 'บันทึกการตั้งค่า ThaiRPG & ปุ่มเมาส์ลง LevelPoints.ini แล้ว'
    } catch {
        $lblIniStatus.ForeColor = $C_RED
        $lblIniStatus.Text = "บันทึกไม่สำเร็จ: $($_.Exception.Message)"
    }
})

$btnResetIni.Add_Click({
    $chkIniRegion.Checked = $true
    $chkIniZones.Checked  = $true
    $chkIniAffix.Checked  = $true
    $chkIniEnrage.Checked = $true
    $chkIniHud.Checked    = $true
    $chkIniTrack.Checked  = $true
    $cmbIniExp.SelectedIndex = 1
    $numElite.Value  = 11
    $numChamp.Value  = 4
    $numMythic.Value = 1
    $numEnrage.Value = 40
    Select-BindCombo $cmbM3 'NONE'
    Select-BindCombo $cmbM4 '1'
    Select-BindCombo $cmbM5 'DASH'
    $chkWgEnable.Checked = $false
    $chkWgNoOcean.Checked = $false
    $chkWgSpawn.Checked = $false
    $chkWgAutoSeed.Checked = $false
    $cmbWgBiome.SelectedIndex = 0
    $cmbWgTerrain.SelectedIndex = 1
    $numWgMobs.Value = 0
    $txtWgSeed.Text = '0'
    $lblIniStatus.ForeColor = $C_GOLD
    $lblIniStatus.Text = 'คืนค่าเริ่มต้นบนหน้าจอแล้ว — กดปุ่ม "บันทึกการตั้งค่าลง LevelPoints.ini" เพื่อยืนยัน'
})

$btnRandSeed.Add_Click({
    $newSeed = Get-Random -Minimum 100000 -Maximum 90000000
    $txtWgSeed.Text = [string]$newSeed
    $chkWgEnable.Checked = $true
    $lblIniStatus.ForeColor = $C_MINT
    $lblIniStatus.Text = "สุ่ม World Seed ใหม่แล้ว: $newSeed (กดปุ่มบันทึกเพื่อเซฟลง LevelPoints.ini)"
})

$btnClearSeed.Add_Click({
    $txtWgSeed.Text = '0'
    $lblIniStatus.ForeColor = $C_MUTED
    $lblIniStatus.Text = 'ตั้งค่า World Seed กลับเป็น 0 (ใช้ Seed เดิมของเกม)'
})

$btnNewWorld.Add_Click({
    $g = $txtDir.Text.Trim()
    try {
        if (Get-Process -Name cubeworld -ErrorAction SilentlyContinue) { throw 'กรุณาปิดเกม Cube World ก่อนรีเซ็ตโลก' }
        if (-not $g -or -not (Test-Path -LiteralPath (Join-Path $g 'cubeworld.exe'))) { throw 'ไม่พบโฟลเดอร์เกม Cube World' }
        $worldDb = Join-Path $g 'Save\world.db'
        if (-not (Test-Path -LiteralPath $worldDb)) {
            [System.Windows.Forms.MessageBox]::Show('ยังไม่มีไฟล์ Save\world.db — เข้าเกมได้เลย ระบบจะสร้างโลกใหม่ตาม Seed ที่ตั้งไว้!', 'พร้อมสร้างโลกใหม่', 'OK', 'Information') | Out-Null
            return
        }
        $ans = [System.Windows.Forms.MessageBox]::Show(
            "ต้องการสำรอง Save\world.db เดิมเก็บไว้ แล้วรีเซ็ตเพื่อสร้างโลกใหม่ตาม Seed ที่ตั้งไว้ใช่ไหม?`n`n• ตัวละคร (characters.db) และเลเวล/แต้ม (LevelPoints.ini) จะยังคงอยู่ 100%`n• ไฟล์โลกเดิมจะถูกสำรองเป็น Save\world_backup_วันที่.db",
            'ยืนยันการสร้างโลกใหม่',
            [System.Windows.Forms.MessageBoxButtons]::YesNo,
            [System.Windows.Forms.MessageBoxIcon]::Question
        )
        if ($ans -ne 'Yes') { return }
        $stamp = (Get-Date).ToString('yyyyMMdd_HHmmss')
        $bakWorld = Join-Path $g "Save\world_backup_$stamp.db"
        Move-Item -LiteralPath $worldDb -Destination $bakWorld -Force
        $lblIniStatus.ForeColor = $C_GREEN
        $lblIniStatus.Text = "สำรองโลกเดิมเป็น Save\world_backup_$stamp.db แล้ว — เปิดเกมเพื่อสร้างโลกใหม่ตาม Seed ได้เลย!"
        Write-Log "สำรองและรีเซ็ต Save\world.db เพื่อสร้างโลกใหม่เรียบร้อยแล้ว"
    } catch {
        $lblIniStatus.ForeColor = $C_RED
        $lblIniStatus.Text = "รีเซ็ตโลกไม่สำเร็จ: $($_.Exception.Message)"
    }
})

$btnOpenIni.Add_Click({
    $g = $txtDir.Text.Trim()
    $ini = if ($g) { Join-Path $g 'Mods\LevelPoints.ini' } else { '' }
    if ($ini -and (Test-Path -LiteralPath $ini)) {
        Start-Process notepad.exe $ini
    } else {
        $lblIniStatus.ForeColor = $C_GOLD
        $lblIniStatus.Text = 'ยังไม่มีไฟล์ LevelPoints.ini (กดปุ่มบันทึกก่อน หรือเข้าเกม 1 ครั้ง)'
    }
})

# --- Tab 3: World Manager Handlers ---
$btnWmRandSeed.Add_Click({
    $txtWmSeed.Text = [string](Get-Random -Minimum 100000 -Maximum 90000000)
})

$btnWmCreate.Add_Click({
    $g = $txtDir.Text.Trim()
    try {
        if (Get-Process -Name cubeworld -ErrorAction SilentlyContinue) { throw 'กรุณาปิดเกม Cube World ก่อนสร้างหรือสลับโลก' }
        if (-not $g -or -not (Test-Path -LiteralPath (Join-Path $g 'cubeworld.exe'))) { throw 'ไม่พบโฟลเดอร์เกม Cube World' }
        $seedVal = 0; [void][int]::TryParse($txtWmSeed.Text.Trim(), [ref]$seedVal)
        if ($seedVal -lt 0) { $seedVal = 0 }
        if ($seedVal -gt 999999999) { $seedVal = 999999999 }
        $terrPct = switch ($cmbWmTerrain.SelectedIndex) { 0 { 75 } 2 { 125 } 3 { 150 } default { 100 } }
        $created = New-ManagedWorld $g @{
            name              = $txtWmName.Text
            seed              = $seedVal
            enableWorldGen    = $chkWmEnable.Checked
            noOcean           = $chkWmNoOcean.Checked
            unrestrictedSpawn = $chkWmSpawn.Checked
            autoRandomSeed    = $chkWmAutoSeed.Checked
            biomeMode         = [Math]::Max(0, $cmbWmBiome.SelectedIndex)
            terrainScalePct   = $terrPct
            extraMobSpawns    = [int]$numWmMobs.Value
        } $true
        Refresh-WorldsList
        $txtWmSeed.Text = [string](Get-Random -Minimum 100000 -Maximum 90000000)
        $lblWmStatus.ForeColor = $C_GREEN
        $lblWmStatus.Text = "สร้างและสลับไปโลก '$($created.name)' (Seed $($created.seed)) แล้ว — เปิดเกมเพื่อสร้างโลกใหม่ได้เลย!"
        Write-Log "สร้างและสลับไปโลกใหม่: $($created.name) (Seed $($created.seed))"
    } catch {
        $lblWmStatus.ForeColor = $C_RED
        $lblWmStatus.Text = "สร้างโลกไม่สำเร็จ: $($_.Exception.Message)"
    }
})

$btnWmSwitch.Add_Click({
    $g = $txtDir.Text.Trim()
    try {
        if (Get-Process -Name cubeworld -ErrorAction SilentlyContinue) { throw 'กรุณาปิดเกม Cube World ก่อนสลับโลก' }
        if ($lstWorlds.SelectedIndex -lt 0) { throw 'กรุณาเลือกโลกที่ต้องการสลับก่อน' }
        $sel = $lstWorlds.SelectedItem
        $sw = Switch-ActiveWorld $g $sel.Id
        Refresh-WorldsList
        $lblWmStatus.ForeColor = $C_GREEN
        $lblWmStatus.Text = "สลับไปโลก '$($sw.name)' และอัปเดตค่า [WorldGen] ลง LevelPoints.ini เรียบร้อยแล้ว!"
        Write-Log "สลับโลกเป็น: $($sw.name)"
    } catch {
        $lblWmStatus.ForeColor = $C_RED
        $lblWmStatus.Text = "สลับโลกไม่สำเร็จ: $($_.Exception.Message)"
    }
})

$btnWmClone.Add_Click({
    $g = $txtDir.Text.Trim()
    try {
        if (Get-Process -Name cubeworld -ErrorAction SilentlyContinue) { throw 'กรุณาปิดเกม Cube World ก่อนสำรองโลก' }
        if ($lstWorlds.SelectedIndex -lt 0) { throw 'กรุณาเลือกโลกที่ต้องการสำรองก่อน' }
        $sel = $lstWorlds.SelectedItem
        $cl = Copy-ManagedWorld $g $sel.Id
        Refresh-WorldsList
        $lblWmStatus.ForeColor = $C_MINT
        $lblWmStatus.Text = "สำรองโลกเป็น '$($cl.name)' เรียบร้อยแล้ว"
    } catch {
        $lblWmStatus.ForeColor = $C_RED
        $lblWmStatus.Text = "สำรองโลกไม่สำเร็จ: $($_.Exception.Message)"
    }
})

$btnWmDelete.Add_Click({
    $g = $txtDir.Text.Trim()
    try {
        if (Get-Process -Name cubeworld -ErrorAction SilentlyContinue) { throw 'กรุณาปิดเกม Cube World ก่อนลบโลก' }
        if ($lstWorlds.SelectedIndex -lt 0) { throw 'กรุณาเลือกโลกที่ต้องการลบก่อน' }
        $sel = $lstWorlds.SelectedItem
        $ans = [System.Windows.Forms.MessageBox]::Show("ต้องการลบโลก '$($sel.Profile.name)' ใช่ไหม?`n(ตัวละครและเลเวลของคุณจะไม่ถูกลบ)", 'ยืนยันการลบโลก', 'YesNo', 'Warning')
        if ($ans -ne 'Yes') { return }
        Remove-ManagedWorld $g $sel.Id
        Refresh-WorldsList
        $lblWmStatus.ForeColor = $C_GOLD
        $lblWmStatus.Text = "ลบโลก '$($sel.Profile.name)' เรียบร้อยแล้ว"
    } catch {
        $lblWmStatus.ForeColor = $C_RED
        $lblWmStatus.Text = "ลบโลกไม่สำเร็จ: $($_.Exception.Message)"
    }
})

# --- Tab 4 & Footer Utility Handlers ---
$openGameFolder = {
    if ($txtDir.Text -and (Test-Path -LiteralPath $txtDir.Text)) { Start-Process explorer.exe $txtDir.Text }
}
$btnOpenGame.Add_Click($openGameFolder)
$lnkFooterGame.Add_LinkClicked($openGameFolder)

$btnOpenLpLog.Add_Click({
    $p = Join-Path $txtDir.Text.Trim() 'Mods\LevelPoints.log'
    if (Test-Path -LiteralPath $p) { Start-Process notepad.exe $p }
    else { [System.Windows.Forms.MessageBox]::Show('ยังไม่มีไฟล์ Mods\LevelPoints.log (ลองเข้าเกมก่อน 1 ครั้ง)', 'ไม่พบไฟล์บันทึก', 'OK', 'Information') | Out-Null }
})

$btnOpenThLog.Add_Click({
    $p = Join-Path $txtDir.Text.Trim() 'Mods\ThaiMod\thai_log.txt'
    if (Test-Path -LiteralPath $p) { Start-Process notepad.exe $p }
    else { [System.Windows.Forms.MessageBox]::Show('ยังไม่มีไฟล์ Mods\ThaiMod\thai_log.txt (ลองเข้าเกมก่อน 1 ครั้ง)', 'ไม่พบไฟล์บันทึก', 'OK', 'Information') | Out-Null }
})

$btnEditRet.Add_Click({
    $p = Join-Path $txtDir.Text.Trim() 'Mods\ThaiMod\retouch_th.txt'
    if (Test-Path -LiteralPath $p) { Start-Process notepad.exe $p }
    elseif (Test-Path -LiteralPath (Join-Path $script:ModDir 'Mods\ThaiMod\retouch_th.txt')) {
        Start-Process notepad.exe (Join-Path $script:ModDir 'Mods\ThaiMod\retouch_th.txt')
    }
})

$form.Add_Shown({
    $form.ActiveControl = $btnInstall
    $txtDir.Select(0, 0)
    $txtDir.ScrollToCaret()
    if ($CaptureDir) {
        try {
            New-Item -ItemType Directory -Force -Path $CaptureDir | Out-Null
            foreach ($t in @(1, 2, 3, 4)) {
                Switch-Tab $t
                $form.Refresh()
                [System.Windows.Forms.Application]::DoEvents()
                $bmp = New-Object System.Drawing.Bitmap($form.Width, $form.Height)
                $form.DrawToBitmap($bmp, (New-Object System.Drawing.Rectangle(0, 0, $form.Width, $form.Height)))
                $bmp.Save((Join-Path $CaptureDir "installer_tab$t.png"), [System.Drawing.Imaging.ImageFormat]::Png)
                $bmp.Dispose()
            }
        } finally {
            $form.Close()
        }
    }
})

Update-Status
if ($txtDir.Text) {
    Write-Log "ตรวจพบโฟลเดอร์เกมอัตโนมัติ: $($txtDir.Text)"
    if (Test-Path -LiteralPath (Join-Path $txtDir.Text 'CubeWorldRetouch.fip')) {
        $cmbLoader.SelectedIndex = 1
    }
}
[void]$form.ShowDialog()
