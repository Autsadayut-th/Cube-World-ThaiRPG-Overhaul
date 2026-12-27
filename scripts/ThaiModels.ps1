Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
if (-not ('ThaiModelIO' -as [type])) {
    Add-Type -TypeDefinition @"
using System.Runtime.InteropServices;
public static class ThaiModelIO {
    [DllImport("kernel32.dll",CharSet=CharSet.Unicode,SetLastError=true)]
    public static extern bool MoveFileEx(string from,string to,int flags);
}
"@
}
# Separate from the legacy uninstaller's recursive ThaiMod_Backup cleanup.
function Get-ModelHash($path) {
    if (![IO.File]::Exists($path)) { return 'absent' }
    return (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
}

function Get-ZipEntryHash($entry) {
    $sha = [Security.Cryptography.SHA256]::Create()
    $s = $entry.Open()
    try { return ([BitConverter]::ToString($sha.ComputeHash($s)) -replace '-','') }
    finally { $s.Dispose(); $sha.Dispose() }
}

function Copy-VerifiedModel($source, $target, $hash) {
    $temp = "$target.$([guid]::NewGuid()).tmp"
    try {
        [IO.File]::Copy($source, $temp)
        if ((Get-ModelHash $temp) -ne $hash) { throw "ตรวจสอบไฟล์ไม่ผ่าน $source" }
        if ([IO.File]::Exists($target)) { if (![ThaiModelIO]::MoveFileEx($temp,$target,9)) { throw "Cannot replace $target" } }
        else { [IO.File]::Move($temp, $target) }
    } finally { [IO.File]::Delete($temp) }
}

function Copy-VerifiedZipEntry($entry, $target, $hash) {
    $temp = "$target.$([guid]::NewGuid()).tmp"
    try {
        [IO.Compression.ZipFileExtensions]::ExtractToFile($entry, $temp, $true)
        if ((Get-ModelHash $temp) -ne $hash) { throw "ตรวจสอบไฟล์ไม่ผ่าน $($entry.Name)" }
        if ([IO.File]::Exists($target)) { if (![ThaiModelIO]::MoveFileEx($temp,$target,9)) { throw "Cannot replace $target" } }
        else { [IO.File]::Move($temp, $target) }
    } finally { [IO.File]::Delete($temp) }
}

function Sync-ThaiModels([string]$gameDir, [string[]]$groups, [switch]$Restore) {
    $root = Join-Path $PSScriptRoot '..\mod\models'
    $sprites = Join-Path $gameDir 'sprites'
    $backup = Join-Path $gameDir 'Mods\ThaiRPG_Models'
    $state = Join-Path $backup 'installed.csv'
    $known = @{}
    $counts = @{weapons=485; creatures=204; 'wild-breeds'=36}
    if ($Restore -and ![IO.File]::Exists($state)) { return 0 }
    if (![IO.Directory]::Exists($sprites)) { throw "ไม่พบ $sprites" }
    if (!$Restore) {
        foreach ($row in Import-Csv -LiteralPath (Join-Path $root 'manifest.csv')) {
            if (!$counts.ContainsKey($row.Group) -or $row.Name -notmatch '^[a-z0-9_-]+\.cub$' -or
                $row.SHA256 -notmatch '^[a-f0-9]{64}$' -or $known.ContainsKey($row.Name)) { throw "Invalid manifest: $($row.Name)" }
            if ($row.PSObject.Properties['Pack'] -and $row.Pack -and $row.Pack -notmatch '^[a-z0-9_-]+/[a-z0-9_-]+\.zip$') {
                throw "Invalid pack: $($row.Pack)"
            }
            $counts[$row.Group]--
            $known[$row.Name] = $row
        }
        foreach ($n in $counts.Values) { if ($n -ne 0) { throw 'รายการโมเดลไม่ครบ 725 ไฟล์' } }
    }
    $saved = @{}
    if ([IO.File]::Exists($state)) {
        foreach ($row in Import-Csv -LiteralPath $state) {
            if ($row.Name -notmatch '^[a-z0-9_-]+\.cub$' -or $row.Original -notmatch '^(absent|[a-f0-9]{64})$' -or
                $row.Installed -notmatch '^[a-f0-9]{64}$' -or $saved.ContainsKey($row.Name)) { throw "Invalid backup: $state" }
            $saved[$row.Name] = $row
        }
        if (!$saved.Count) { throw "Empty backup: $state" }
    }
    $archives = @{}
    try {
        $plan = @()
        $rows = if ($Restore) { $saved.Values } else { $known.Values | Where-Object { $_.Group -in $groups } }
        foreach ($row in $rows) {
            $name = $row.Name
            $dst = Join-Path $sprites $name
            $bak = Join-Path $backup $name
            $current = Get-ModelHash $dst
            $old = $saved[$name]
            if ($old) {
                if ((Get-ModelHash $bak) -ne $old.Original) { throw "ไฟล์สำรองเสียหาย $bak" }
                if ($current -notin @('absent',$old.Original,$old.Installed)) { throw "พบโมเดลที่แก้ไขภายหลัง กรุณาแยกไฟล์นี้ไว้ก่อน $dst" }
            }
            $src = $null
            $entry = $null
            if ($Restore) { $src = $bak; $wanted = $old.Original }
            else {
                $wanted = $row.SHA256
                $packRel = if ($row.PSObject.Properties['Pack']) { $row.Pack } else { '' }
                if ($packRel) {
                    $zipPath = Join-Path $root ($packRel -replace '/','\')
                    if (![IO.File]::Exists($zipPath)) { throw "ไม่พบไฟล์แพ็กโมเดล $zipPath" }
                    if (!$archives.ContainsKey($zipPath)) {
                        $archives[$zipPath] = [IO.Compression.ZipFile]::OpenRead($zipPath)
                    }
                    $entry = $archives[$zipPath].GetEntry($name)
                    if (!$entry -or (Get-ZipEntryHash $entry) -ne $wanted) { throw "ไฟล์โมเดลขาดหรือเสียหาย $packRel::$name" }
                } else {
                    $src = Join-Path (Join-Path $root $row.Group) $name
                    if ((Get-ModelHash $src) -ne $wanted) { throw "ไฟล์โมเดลขาดหรือเสียหาย $src" }
                }
                if (!$old) {
                    $saved[$name] = [pscustomobject]@{Name=$name; Original=$current; Installed=$wanted}
                } else { $old.Installed = $wanted }
            }
            $plan += [pscustomobject]@{Source=$src; Entry=$entry; Target=$dst; Backup=$bak; First=(!$old); Before=$current; Hash=$wanted}
        }
        if (!$plan.Count) { return 0 }
        if (!$Restore) {
            [void][IO.Directory]::CreateDirectory($backup)
            foreach ($op in $plan) {
                if (!$op.First) { continue }
                if ([IO.File]::Exists($op.Backup)) {
                    if ((Get-ModelHash $op.Backup) -ne $op.Before) { throw "พบไฟล์สำรองเดิม $($op.Backup)" }
                } elseif ($op.Before -ne 'absent') { Copy-VerifiedModel $op.Target $op.Backup $op.Before }
            }
            # Publish recovery data before changing any game files.
            $tmp = "$state.$([guid]::NewGuid()).tmp"
            try {
                $saved.Values | Export-Csv -LiteralPath $tmp -NoTypeInformation -Encoding UTF8
                Copy-VerifiedModel $tmp $state (Get-ModelHash $tmp)
            } finally { [IO.File]::Delete($tmp) }
        }
        foreach ($op in $plan) {
            if ($op.Hash -eq $op.Before) { continue }
            if ((Get-ModelHash $op.Target) -ne $op.Before) { throw "ไฟล์เปลี่ยนระหว่างติดตั้ง $($op.Target)" }
            if ($op.Hash -eq 'absent') { [IO.File]::Delete($op.Target) }
            elseif ($op.Entry) { Copy-VerifiedZipEntry $op.Entry $op.Target $op.Hash }
            else { Copy-VerifiedModel $op.Source $op.Target $op.Hash }
        }
        foreach ($op in $plan) {
            if ((Get-ModelHash $op.Target) -ne $op.Hash) { throw "ตรวจสอบไม่ผ่าน $($op.Target)" }
        }
        if ($Restore) {
            [IO.File]::Delete($state)
            foreach ($op in $plan) { [IO.File]::Delete($op.Backup) }
            if (![IO.Directory]::GetFileSystemEntries($backup).Length) { [IO.Directory]::Delete($backup) }
        }
        return $plan.Count
    } finally {
        foreach ($z in $archives.Values) { $z.Dispose() }
    }
}
