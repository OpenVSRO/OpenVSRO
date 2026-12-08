<#
.SYNOPSIS
Builds OpenVSRO programs and prepares their toolchain and original binary inputs.

.PARAMETER Originals
One folder containing your own original server, launcher and client executables.

.PARAMETER Fast
Build C++ targets without LTCG in an isolated output directory. This is faster but changes
code generation.

.PARAMETER Target
Build a target without opening the interactive menu.

.PARAMETER NoOriginals
Use the minimal built-in client resources and skip publishing keyed Server.cfg files. Intended
for automated builds that do not have the user's original executables.

.PARAMETER Clean
Remove generated build output before building the selected target. Cached original inputs are kept.

.PARAMETER AgentXtrapDetectionOff
Build the AgentServer target with XTrap detection disabled.
#>
[CmdletBinding()]
param(
    [string] $Originals,
    [switch] $Fast,
    [ValidateSet(
        'menu', 'setup', 'all', 'servers', 'clients', 'everything', 'release', 'clean', 'client_lib',
        'certificationserver', 'agent', 'download', 'farm', 'gateway', 'global', 'machine',
        'gameserver', 'shard', 'launcher', 'client', 'gfxfilemanager'
    )]
    [string] $Target = 'menu',
    [switch] $NoOriginals,
    [switch] $Clean,
    [switch] $AgentXtrapDetectionOff
)

$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$downloadDir = Join-Path $root 'toolchain\_downloads'
$originalInputDir = Join-Path $root 'build\inputs'
$serverOut = if ($Fast) { 'build\fast\server' } else { 'build\server' }
$clientOut = if ($Fast) { 'build\fast\client' } else { 'build\client' }
$serverDistribution = @(
    @{ Source = 'AgentServer.exe'; Output = 'AgentServer.exe' },
    @{ Source = 'DownloadServer.exe'; Output = 'DownloadServer.exe' },
    @{ Source = 'FarmManager.exe'; Output = 'FarmManager.exe' },
    @{ Source = 'GatewayServer.exe'; Output = 'GatewayServer.exe' },
    @{ Source = 'GlobalManager.exe'; Output = 'GlobalManager.exe' },
    @{ Source = 'MachineManager.exe'; Output = 'MachineManager.exe' },
    @{ Source = 'GFXFileManager.dll'; Output = 'GFXFileManager.dll' },
    @{ Source = 'SR_GameServer.exe'; Output = 'SR_GameServer.exe' },
    @{ Source = 'SR_ShardManager.exe'; Output = 'SR_ShardManager.exe' }
)
$clientDistribution = @(
    @{ Source = 'GFXFileManager.dll'; Output = 'GFXFileManager.dll' },
    @{ Source = 'Silkroad.exe'; Output = 'Silkroad.exe' },
    @{ Source = 'sro_client.exe'; Output = 'SRO_Client.exe' }
)
$rustToolchain = 'stable-x86_64-pc-windows-gnu'
$rustTarget = 'i686-pc-windows-gnu'
$mingwRelease = '16.2.0-rt_v14-rev1'
$mingwX64ArchiveName = 'x86_64-16.2.0-release-posix-seh-ucrt-rt_v14-rev1.7z'
$mingwX64Sha256 = '26788998d615856a915e1eeacb0854fce87bc608fa9a0c16f96bcbfdcf3415c0'
$mingwX86ArchiveName = 'i686-16.2.0-release-posix-dwarf-ucrt-rt_v14-rev1.7z'
$mingwX86Sha256 = 'f060413ae25d008797a50670b3a5c44055ab3e99af9bbe595135e29c71f9ac6a'
$sevenZipVersion = '26.06'
$sevenZipSha256 = 'e80db2dad715a6c5adabe292d31ed54e11f4e9b99ca349827b50573b175891bc'

Set-Location $root
if ($NoOriginals -and $Originals) {
    throw '-NoOriginals cannot be used together with -Originals.'
}
if ($NoOriginals) {
    Remove-Item Env:OPENVSRO_LAUNCHER_RES_FILE -ErrorAction SilentlyContinue
    Remove-Item Env:OPENVSRO_CLIENT_RES_FILE -ErrorAction SilentlyContinue
}

function Assert-ByteRange {
    param([byte[]] $Bytes, [long] $Offset, [long] $Length)

    if ($Offset -lt 0 -or $Length -lt 0 -or $Offset + $Length -gt $Bytes.Length) {
        throw 'The original executable contains an invalid or truncated PE structure.'
    }
}

function Read-PeUInt16 {
    param([byte[]] $Bytes, [long] $Offset)
    Assert-ByteRange -Bytes $Bytes -Offset $Offset -Length 2
    return [BitConverter]::ToUInt16($Bytes, [int]$Offset)
}

function Read-PeUInt32 {
    param([byte[]] $Bytes, [long] $Offset)
    Assert-ByteRange -Bytes $Bytes -Offset $Offset -Length 4
    return [long][BitConverter]::ToUInt32($Bytes, [int]$Offset)
}

function Read-PeImage {
    param([string] $Path)

    $bytes = [IO.File]::ReadAllBytes($Path)
    if ($bytes.Length -lt 64 -or [Text.Encoding]::ASCII.GetString($bytes, 0, 2) -ne 'MZ') {
        throw "$Path is not a valid PE executable."
    }
    $peOffset = Read-PeUInt32 -Bytes $bytes -Offset 0x3C
    Assert-ByteRange -Bytes $bytes -Offset $peOffset -Length 24
    if ([Text.Encoding]::ASCII.GetString($bytes, [int]$peOffset, 4) -ne "PE`0`0") {
        throw "$Path is not a valid PE executable."
    }

    $sectionCount = Read-PeUInt16 -Bytes $bytes -Offset ($peOffset + 6)
    $optionalSize = Read-PeUInt16 -Bytes $bytes -Offset ($peOffset + 20)
    $optionalOffset = $peOffset + 24
    Assert-ByteRange -Bytes $bytes -Offset $optionalOffset -Length $optionalSize
    $magic = Read-PeUInt16 -Bytes $bytes -Offset $optionalOffset
    if ($magic -eq 0x10B) {
        $dataDirectoryOffset = $optionalOffset + 96
        $imageBase = Read-PeUInt32 -Bytes $bytes -Offset ($optionalOffset + 28)
    } elseif ($magic -eq 0x20B) {
        $dataDirectoryOffset = $optionalOffset + 112
        $imageBase = Read-PeUInt32 -Bytes $bytes -Offset ($optionalOffset + 24)
    } else {
        throw "$Path uses an unsupported PE optional-header format."
    }

    $sections = New-Object 'System.Collections.Generic.List[object]'
    $sectionOffset = $optionalOffset + $optionalSize
    for ($index = 0; $index -lt $sectionCount; $index++) {
        $current = $sectionOffset + 40 * $index
        Assert-ByteRange -Bytes $bytes -Offset $current -Length 40
        $name = [Text.Encoding]::ASCII.GetString($bytes, [int]$current, 8).TrimEnd([char]0)
        $virtualSize = Read-PeUInt32 -Bytes $bytes -Offset ($current + 8)
        $virtualAddress = Read-PeUInt32 -Bytes $bytes -Offset ($current + 12)
        $rawSize = Read-PeUInt32 -Bytes $bytes -Offset ($current + 16)
        $rawOffset = Read-PeUInt32 -Bytes $bytes -Offset ($current + 20)
        Assert-ByteRange -Bytes $bytes -Offset $rawOffset -Length $rawSize
        [void]$sections.Add([PSCustomObject]@{
            Name = $name
            Address = $imageBase + $virtualAddress
            VirtualAddress = $virtualAddress
            VirtualSize = $virtualSize
            RawOffset = $rawOffset
            RawSize = $rawSize
        })
    }

    return [PSCustomObject]@{
        Path = $Path
        Bytes = $bytes
        ImageBase = $imageBase
        Sections = $sections.ToArray()
        DataDirectoryOffset = $dataDirectoryOffset
    }
}

function Get-PeSection {
    param($Image, [string] $Name)

    $section = $Image.Sections | Where-Object { $_.Name -eq $Name } | Select-Object -First 1
    if (-not $section) {
        throw "$($Image.Path) is missing the $Name section."
    }
    return $section
}

function Convert-PeRvaToOffset {
    param($Image, [long] $Rva)

    foreach ($section in $Image.Sections) {
        $mappedSize = [Math]::Min([Math]::Max($section.VirtualSize, $section.RawSize), $section.RawSize)
        if ($Rva -ge $section.VirtualAddress -and $Rva -lt ($section.VirtualAddress + $mappedSize)) {
            return [long]($section.RawOffset + $Rva - $section.VirtualAddress)
        }
    }
    throw ('RVA 0x{0:X} is outside the file-backed PE sections in {1}.' -f $Rva, $Image.Path)
}

function Convert-PeVaToOffset {
    param($Image, [long] $Va)

    foreach ($section in $Image.Sections) {
        $sectionVa = $Image.ImageBase + $section.VirtualAddress
        $mappedSize = [Math]::Min([Math]::Max($section.VirtualSize, $section.RawSize), $section.RawSize)
        if ($Va -ge $sectionVa -and $Va -lt ($sectionVa + $mappedSize)) {
            return [long]($section.RawOffset + $Va - $sectionVa)
        }
    }
    return $null
}

function Read-PeCString {
    param($Image, [long] $Va, [int] $Limit = 512)

    $offset = Convert-PeVaToOffset -Image $Image -Va $Va
    if ($null -eq $offset) { return $null }
    $end = [Math]::Min($offset + $Limit, $Image.Bytes.Length)
    for ($index = $offset; $index -lt $end; $index++) {
        if ($Image.Bytes[[int]$index] -eq 0) {
            return [Text.Encoding]::ASCII.GetString(
                $Image.Bytes, [int]$offset, [int]($index - $offset))
        }
    }
    return $null
}

function Find-PeStringAddresses {
    param($Image, [string] $SectionName, [string] $Value)

    $section = Get-PeSection -Image $Image -Name $SectionName
    $content = [Text.Encoding]::ASCII.GetString(
        $Image.Bytes, [int]$section.RawOffset, [int]$section.RawSize)
    $needle = $Value + [char]0
    $addresses = New-Object 'System.Collections.Generic.List[long]'
    $start = 0
    while ($start -lt $content.Length) {
        $position = $content.IndexOf($needle, $start, [StringComparison]::Ordinal)
        if ($position -lt 0) { break }
        $absoluteOffset = $section.RawOffset + $position
        if ($absoluteOffset -eq $section.RawOffset -or
            $Image.Bytes[[int]($absoluteOffset - 1)] -eq 0) {
            [void]$addresses.Add($Image.ImageBase + $section.VirtualAddress + $position)
        }
        $start = $position + 1
    }
    return $addresses.ToArray()
}

function Find-PeBytePatternOffsets {
    param([byte[]] $Bytes, [long] $Start, [long] $Length, [byte[]] $Pattern)

    $matches = New-Object 'System.Collections.Generic.List[long]'
    $last = $Start + $Length - $Pattern.Length
    for ($offset = $Start; $offset -le $last; $offset++) {
        $match = $true
        for ($index = 0; $index -lt $Pattern.Length; $index++) {
            if ($Bytes[[int]($offset + $index)] -ne $Pattern[$index]) {
                $match = $false
                break
            }
        }
        if ($match) { [void]$matches.Add($offset) }
    }
    return $matches.ToArray()
}

function Test-PeKeyText {
    param([AllowEmptyString()][string] $Value)

    if (-not $Value) { return $false }
    foreach ($character in $Value.ToCharArray()) {
        $code = [int]$character
        if ($code -lt 0x21 -or $code -gt 0x7E -or $character -eq '"' -or $character -eq '\') {
            return $false
        }
    }
    return $true
}

function Get-UniqueExtractedValue {
    param([string[]] $Values, [string] $Description)

    $distinct = @($Values | Sort-Object -CaseSensitive -Unique)
    if ($distinct.Count -eq 0) {
        throw "$Description was not found; the original executable does not contain the expected code."
    }
    if ($distinct.Count -ne 1) {
        throw "$Description is ambiguous: $($distinct.Count) different values were found."
    }
    return $distinct[0]
}

function Get-SilkDataHashKey {
    param([string] $Path)

    $image = Read-PeImage -Path $Path
    $text = Get-PeSection -Image $image -Name '.text'
    $format = '%d.%d.%d.%d.%s'
    $keys = New-Object 'System.Collections.Generic.List[string]'
    foreach ($formatVa in (Find-PeStringAddresses -Image $image -SectionName '.rdata' -Value $format)) {
        $pattern = New-Object byte[] 5
        $pattern[0] = 0x68
        [Array]::Copy([BitConverter]::GetBytes([uint32]$formatVa), 0, $pattern, 1, 4)
        $pushOffsets = Find-PeBytePatternOffsets -Bytes $image.Bytes `
            -Start $text.RawOffset -Length $text.RawSize -Pattern $pattern
        foreach ($pushOffset in $pushOffsets) {
            $pushVa = $image.ImageBase + $text.VirtualAddress + $pushOffset - $text.RawOffset
            for ($back = 5; $back -lt 0x30; $back++) {
                $candidateOffset = Convert-PeVaToOffset -Image $image -Va ($pushVa - $back)
                if ($null -eq $candidateOffset -or $image.Bytes[[int]$candidateOffset] -ne 0x68) {
                    continue
                }
                $targetVa = Read-PeUInt32 -Bytes $image.Bytes -Offset ($candidateOffset + 1)
                $key = Read-PeCString -Image $image -Va $targetVa
                if ($key -and $key.Length -ge 8 -and (Test-PeKeyText -Value $key) -and
                    -not ($keys.ToArray() -ccontains $key)) {
                    [void]$keys.Add($key)
                    break
                }
            }
        }
    }
    return Get-UniqueExtractedValue -Values $keys.ToArray() `
        -Description 'SilkDataHashKey from SR_GameServer.exe'
}

function Get-CertifyUserKey {
    param([string] $Path)

    $image = Read-PeImage -Path $Path
    $section = Get-PeSection -Image $image -Name '.rdata'
    $prefix = "exec _CertifyUser '%s','%s','"
    $content = [Text.Encoding]::ASCII.GetString(
        $image.Bytes, [int]$section.RawOffset, [int]$section.RawSize)
    $keys = New-Object 'System.Collections.Generic.List[string]'
    $start = 0
    while ($start -lt $content.Length) {
        $position = $content.IndexOf($prefix, $start, [StringComparison]::Ordinal)
        if ($position -lt 0) { break }
        $va = $image.ImageBase + $section.VirtualAddress + $position
        $sql = Read-PeCString -Image $image -Va $va
        if ($sql -and $sql.EndsWith("'")) {
            $key = $sql.Substring($prefix.Length, $sql.Length - $prefix.Length - 1)
            if ($key -cmatch '^[0-9A-Za-z]+$' -and -not ($keys.ToArray() -ccontains $key)) {
                [void]$keys.Add($key)
            }
        }
        $start = $position + 1
    }
    return Get-UniqueExtractedValue -Values $keys.ToArray() `
        -Description 'CertifyUserKey from GatewayServer.exe'
}

function Get-PeResourceName {
    param([byte[]] $Bytes, [long] $ResourceBase, [long] $NameField)

    if (($NameField -band 0x80000000L) -ne 0) {
        $offset = $ResourceBase + ($NameField -band 0x7FFFFFFFL)
        $length = Read-PeUInt16 -Bytes $Bytes -Offset $offset
        Assert-ByteRange -Bytes $Bytes -Offset ($offset + 2) -Length (2 * $length)
        return [Text.Encoding]::Unicode.GetString($Bytes, [int]($offset + 2), 2 * $length)
    }
    return [int]($NameField -band 0xFFFF)
}

function Get-PeResourceDirectoryEntries {
    param([byte[]] $Bytes, [long] $DirectoryOffset, [long] $ResourceBase)

    Assert-ByteRange -Bytes $Bytes -Offset $DirectoryOffset -Length 16
    $namedCount = Read-PeUInt16 -Bytes $Bytes -Offset ($DirectoryOffset + 12)
    $idCount = Read-PeUInt16 -Bytes $Bytes -Offset ($DirectoryOffset + 14)
    $count = $namedCount + $idCount
    Assert-ByteRange -Bytes $Bytes -Offset ($DirectoryOffset + 16) -Length (8 * $count)
    $entries = New-Object 'System.Collections.Generic.List[object]'
    for ($index = 0; $index -lt $count; $index++) {
        $entryOffset = $DirectoryOffset + 16 + 8 * $index
        $nameField = Read-PeUInt32 -Bytes $Bytes -Offset $entryOffset
        $target = Read-PeUInt32 -Bytes $Bytes -Offset ($entryOffset + 4)
        [void]$entries.Add([PSCustomObject]@{
            Name = Get-PeResourceName -Bytes $Bytes -ResourceBase $ResourceBase -NameField $nameField
            Target = $target
        })
    }
    return $entries.ToArray()
}

function Get-PeResources {
    param($Image)

    $resourceRva = Read-PeUInt32 -Bytes $Image.Bytes `
        -Offset ($Image.DataDirectoryOffset + 2 * 8)
    if (-not $resourceRva) {
        throw "$($Image.Path) does not contain a PE resource directory."
    }
    $resourceBase = Convert-PeRvaToOffset -Image $Image -Rva $resourceRva
    $resources = New-Object 'System.Collections.Generic.List[object]'
    foreach ($typeEntry in (Get-PeResourceDirectoryEntries -Bytes $Image.Bytes `
                -DirectoryOffset $resourceBase -ResourceBase $resourceBase)) {
        if (($typeEntry.Target -band 0x80000000L) -eq 0) { continue }
        $nameDirectory = $resourceBase + ($typeEntry.Target -band 0x7FFFFFFFL)
        foreach ($nameEntry in (Get-PeResourceDirectoryEntries -Bytes $Image.Bytes `
                    -DirectoryOffset $nameDirectory -ResourceBase $resourceBase)) {
            if (($nameEntry.Target -band 0x80000000L) -eq 0) { continue }
            $languageDirectory = $resourceBase + ($nameEntry.Target -band 0x7FFFFFFFL)
            foreach ($languageEntry in (Get-PeResourceDirectoryEntries -Bytes $Image.Bytes `
                        -DirectoryOffset $languageDirectory -ResourceBase $resourceBase)) {
                if (($languageEntry.Target -band 0x80000000L) -ne 0) { continue }
                $dataEntryOffset = $resourceBase + $languageEntry.Target
                $dataRva = Read-PeUInt32 -Bytes $Image.Bytes -Offset $dataEntryOffset
                $dataSize = Read-PeUInt32 -Bytes $Image.Bytes -Offset ($dataEntryOffset + 4)
                $dataOffset = Convert-PeRvaToOffset -Image $Image -Rva $dataRva
                Assert-ByteRange -Bytes $Image.Bytes -Offset $dataOffset -Length $dataSize
                $blob = New-Object byte[] ([int]$dataSize)
                [Array]::Copy($Image.Bytes, [int]$dataOffset, $blob, 0, [int]$dataSize)
                if ($typeEntry.Name -ne 24) {
                    [void]$resources.Add([PSCustomObject]@{
                        Type = $typeEntry.Name
                        Name = $nameEntry.Name
                        Language = [int]($languageEntry.Name -band 0xFFFF)
                        Data = $blob
                    })
                }
            }
        }
    }
    return $resources.ToArray()
}

function Write-ResIdentifier {
    param([IO.BinaryWriter] $Writer, $Identifier)

    if ($Identifier -is [string]) {
        $nameBytes = [Text.Encoding]::Unicode.GetBytes($Identifier.ToUpperInvariant() + [char]0)
        $Writer.Write($nameBytes)
    } else {
        $Writer.Write([UInt16]0xFFFF)
        $Writer.Write([UInt16]$Identifier)
    }
}

function Write-ResPadding {
    param([IO.BinaryWriter] $Writer, [int] $Length)
    $padding = (4 - ($Length % 4)) % 4
    for ($index = 0; $index -lt $padding; $index++) { $Writer.Write([byte]0) }
}

function Write-PeResourcesToRes {
    param([string] $Path, [object[]] $Resources)

    $stream = New-Object IO.MemoryStream
    $writer = New-Object IO.BinaryWriter($stream)
    try {
        $writer.Write([UInt32]0)
        $writer.Write([UInt32]32)
        $writer.Write([UInt16]0xFFFF)
        $writer.Write([UInt16]0)
        $writer.Write([UInt16]0xFFFF)
        $writer.Write([UInt16]0)
        $writer.Write([UInt32]0)
        $writer.Write([UInt16]0)
        $writer.Write([UInt16]0)
        $writer.Write([UInt32]0)
        $writer.Write([UInt32]0)
        foreach ($resource in $Resources) {
            $header = New-Object IO.MemoryStream
            $headerWriter = New-Object IO.BinaryWriter($header)
            try {
                Write-ResIdentifier -Writer $headerWriter -Identifier $resource.Type
                Write-ResIdentifier -Writer $headerWriter -Identifier $resource.Name
                Write-ResPadding -Writer $headerWriter -Length ([int]$header.Length)
                $headerWriter.Write([UInt32]0)
                $headerWriter.Write([UInt16]0x1030)
                $headerWriter.Write([UInt16]$resource.Language)
                $headerWriter.Write([UInt32]0)
                $headerWriter.Write([UInt32]0)
                $headerBytes = $header.ToArray()
                $writer.Write([UInt32]$resource.Data.Length)
                $writer.Write([UInt32](8 + $headerBytes.Length))
                $writer.Write($headerBytes)
                $writer.Write([byte[]]$resource.Data)
                Write-ResPadding -Writer $writer -Length $resource.Data.Length
            } finally {
                $headerWriter.Dispose()
                $header.Dispose()
            }
        }
        [IO.File]::WriteAllBytes($Path, $stream.ToArray())
    } finally {
        $writer.Dispose()
        $stream.Dispose()
    }
}

function Find-OriginalBinaries {
    param([string] $Folder)

    if (-not (Test-Path -LiteralPath $Folder -PathType Container)) {
        throw "Originals folder not found: $Folder"
    }
    $files = @{}
    foreach ($name in @('SR_GameServer.exe', 'GatewayServer.exe', 'silkroad.exe', 'sro_client.exe')) {
        $matches = @(Get-ChildItem -LiteralPath $Folder -Filter $name -File -Recurse -ErrorAction Stop)
        if ($matches.Count -eq 0) {
            throw "The selected folder does not contain $name."
        }
        if ($matches.Count -gt 1) {
            throw "The selected folder contains multiple files named $name. Keep one original of each name in that folder."
        }
        $files[$name] = $matches[0].FullName
    }
    return $files
}

function Set-OriginalBuildVariables {
    $env:OPENVSRO_LAUNCHER_RES_FILE = 'build\inputs\Launcher.res'
    $env:OPENVSRO_CLIENT_RES_FILE = 'build\inputs\Client.res'
}

function Prepare-OriginalInputs {
    if ($NoOriginals) { return }

    $launcherRes = Join-Path $originalInputDir 'Launcher.res'
    $clientRes = Join-Path $originalInputDir 'Client.res'
    $keysConfig = Join-Path $originalInputDir 'ServerKeys.cfg'
    $cached = (Test-Path -LiteralPath $launcherRes -PathType Leaf) -and
        (Test-Path -LiteralPath $clientRes -PathType Leaf) -and
        (Test-Path -LiteralPath $keysConfig -PathType Leaf)
    if ($cached -and -not $Originals) {
        $silkKey = Get-ServerConfigValue -Path $keysConfig `
            -Block 'SR_GameServer' -Key 'SilkDataHashKey'
        $certifyKey = Get-ServerConfigValue -Path $keysConfig `
            -Block 'GatewayServer' -Key 'CertifyUserKey'
        $cached = (Get-Item -LiteralPath $launcherRes).Length -gt 0 -and
            (Get-Item -LiteralPath $clientRes).Length -gt 0 -and
            (Test-ServerConfigKey -Key 'SilkDataHashKey' -Value $silkKey) -and
            (Test-ServerConfigKey -Key 'CertifyUserKey' -Value $certifyKey)
    }
    if ($cached -and -not $Originals) {
        Set-OriginalBuildVariables
        return
    }

    $folder = $Originals
    while (-not $folder) {
        $folder = Read-Host 'Enter the one folder containing the four original EXE files (Global, GameServer, SRO_Client, Silkroad)'
        if ([string]::IsNullOrWhiteSpace($folder)) { $folder = $null }
    }
    if ($folder) { $folder = $folder.Trim().Trim([char]'"') }
    if ([string]::IsNullOrWhiteSpace($folder)) { $folder = $null }
    $binaries = $null
    while ($true) {
        try {
            $binaries = Find-OriginalBinaries -Folder $folder
            break
        } catch {
            if ($Originals) { throw }
            Write-Warning $_.Exception.Message
            $folder = Read-Host 'Choose the folder containing all four original EXE files'
            if ([string]::IsNullOrWhiteSpace($folder)) { $folder = $null }
            while (-not $folder) {
                $folder = Read-Host 'A folder path is required'
            }
            $folder = $folder.Trim().Trim([char]'"')
        }
    }

    $template = Join-Path $root 'Server.cfg'
    if (-not (Test-Path -LiteralPath $template -PathType Leaf)) {
        throw "Server configuration template is missing: $template"
    }
    New-Item -ItemType Directory -Force -Path $originalInputDir | Out-Null
    $tempDir = Join-Path $originalInputDir ('.preparing-' + [guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Force -Path $tempDir | Out-Null
    try {
        $launcherImage = Read-PeImage -Path $binaries['silkroad.exe']
        $launcherResources = Get-PeResources -Image $launcherImage
        if (-not ($launcherResources | Where-Object { $_.Type -eq 5 -and $_.Name -eq 102 })) {
            throw 'The selected silkroad.exe does not contain the required launcher dialog (resource 102).'
        }
        Write-PeResourcesToRes -Path (Join-Path $tempDir 'Launcher.res') -Resources $launcherResources

        $clientImage = Read-PeImage -Path $binaries['sro_client.exe']
        $clientResources = Get-PeResources -Image $clientImage
        if (-not ($clientResources | Where-Object { $_.Type -eq 5 -and $_.Name -eq 164 })) {
            throw 'The selected sro_client.exe does not contain the required client dialog (resource 164).'
        }
        Write-PeResourcesToRes -Path (Join-Path $tempDir 'Client.res') -Resources $clientResources

        $silkKey = Get-SilkDataHashKey -Path $binaries['SR_GameServer.exe']
        $certifyKey = Get-CertifyUserKey -Path $binaries['GatewayServer.exe']
        $generatedKeys = Join-Path $tempDir 'ServerKeys.cfg'
        Copy-Item -LiteralPath $template -Destination $generatedKeys
        Set-ServerConfigValue -Path $generatedKeys -Block 'SR_GameServer' `
            -Key 'SilkDataHashKey' -Value $silkKey
        Set-ServerConfigValue -Path $generatedKeys -Block 'GatewayServer' `
            -Key 'CertifyUserKey' -Value $certifyKey

        New-Item -ItemType Directory -Force -Path $originalInputDir | Out-Null
        foreach ($name in @('Launcher.res', 'Client.res', 'ServerKeys.cfg')) {
            Move-Item -LiteralPath (Join-Path $tempDir $name) `
                -Destination (Join-Path $originalInputDir $name) -Force
        }
        Write-Host 'Original server keys and client/launcher resources are ready in build\inputs.' `
            -ForegroundColor Green
    } finally {
        if (Test-Path -LiteralPath $tempDir) {
            Remove-Item -LiteralPath $tempDir -Recurse -Force
        }
    }
    Set-OriginalBuildVariables
    $script:Originals = $null
}

function Get-CurlPath {
    $curl = Join-Path $env:SystemRoot 'System32\curl.exe'
    if (-not (Test-Path $curl)) {
        throw 'curl.exe is required to download build prerequisites. Install a supported Windows version with curl.exe and retry.'
    }
    return $curl
}

function Download-File {
    param(
        [string] $Url,
        [string] $Destination
    )

    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $Destination) | Out-Null
    Write-Host "Downloading $([System.IO.Path]::GetFileName($Destination)) ..."
    & (Get-CurlPath) --fail --location --retry 3 --output $Destination $Url
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path $Destination)) {
        throw "Download failed: $Url"
    }
}

function Assert-Sha256 {
    param(
        [string] $Path,
        [string] $Expected
    )

    $actual = (Get-FileHash -Path $Path -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($actual -ne $Expected.ToLowerInvariant()) {
        throw "SHA-256 verification failed for $Path. Expected $Expected, got $actual."
    }
    Write-Host "SHA-256 verified: $([System.IO.Path]::GetFileName($Path))" -ForegroundColor Green
}

function Ensure-CppToolchain {
    $compiler = Join-Path $root 'toolchain\msvc8sp1\VC\bin\cl.exe'
    $nmake = Join-Path $root 'toolchain\msvc8sp1\VC\bin\nmake.exe'
    if (-not (Test-Path $compiler) -or -not (Test-Path $nmake)) {
        Write-Host 'Visual C++ 2005 SP1 toolchain is missing; downloading and verifying it.' -ForegroundColor Yellow
        $mainArchive = Join-Path $downloadDir 'msvc800_sp1.tar.gz'
        $alternateArchive = Join-Path $downloadDir 'ffxiv_msvc8sp1.tar.gz'
        Download-File -Url 'https://github.com/archaic-msvc/msvc800_sp1/archive/4b1bafba636f67eb76f548f0f0e7f38864091a4a.tar.gz' `
            -Destination $mainArchive
        Assert-Sha256 -Path $mainArchive `
            -Expected '7ddbb5064be4bac26412f1f09a837bd5b533c2f84fa03cb6ed412a573d8a89eb'
        Download-File -Url 'https://github.com/Drahsid/ffxiv_msvc8.0sp1/archive/0d6f444cfc120e4e62a092726844fa310c74b1bc.tar.gz' `
            -Destination $alternateArchive
        Assert-Sha256 -Path $alternateArchive `
            -Expected 'e728de13878c2876e855e2206fc4b8b0a52a3e801c29bd8e0478ef1670aa7be7'

        $tar = Join-Path $env:SystemRoot 'System32\tar.exe'
        if (-not (Test-Path -LiteralPath $tar)) {
            throw 'Windows tar.exe is required to extract the verified compiler archives.'
        }
        $toolchainDir = Join-Path $root 'toolchain\msvc8sp1'
        $alternateDir = Join-Path $downloadDir ('msvc8-crosscheck-' + [guid]::NewGuid().ToString('N'))
        New-Item -ItemType Directory -Force -Path $toolchainDir, $alternateDir | Out-Null
        try {
            & $tar -xzf $mainArchive -C $toolchainDir --strip-components=1
            if ($LASTEXITCODE -ne 0) {
                throw 'Could not extract the verified MSVC toolchain archive.'
            }
            & $tar -xzf $alternateArchive -C $alternateDir --strip-components=1
            if ($LASTEXITCODE -ne 0) {
                throw 'Could not extract the independent MSVC toolchain archive for verification.'
            }

            $primaryHashes = @{}
            Get-ChildItem -LiteralPath $toolchainDir -Recurse -File |
                Where-Object { $_.Extension -in @('.exe', '.dll') } |
                ForEach-Object {
                    $name = $_.Name.ToLowerInvariant()
                    $hash = (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash
                    if (-not $primaryHashes.ContainsKey($name)) {
                        $primaryHashes[$name] = @()
                    }
                    $primaryHashes[$name] += $hash
                }
            $checked = 0
            Get-ChildItem -LiteralPath $alternateDir -Recurse -File |
                Where-Object { $_.Extension -in @('.exe', '.dll') } |
                ForEach-Object {
                    $name = $_.Name.ToLowerInvariant()
                    if ($primaryHashes.ContainsKey($name)) {
                        $checked++
                        $hash = (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash
                        if ($primaryHashes[$name] -notcontains $hash) {
                            throw "MSVC compiler file '$name' differs between the two pinned archives."
                        }
                    }
                }
            if ($checked -lt 10) {
                throw "Only $checked compiler binaries could be cross-checked between the pinned archives."
            }
        } finally {
            if (Test-Path -LiteralPath $alternateDir) {
                Remove-Item -LiteralPath $alternateDir -Recurse -Force
            }
        }
        if (-not (Test-Path -LiteralPath $compiler) -or -not (Test-Path -LiteralPath $nmake)) {
            throw 'The verified compiler archive did not contain cl.exe and nmake.exe.'
        }
        Write-Host "Compiler toolchain verified against $checked binaries." -ForegroundColor Green
    }
    $banner = (& cmd /c "`"$compiler`" 2>&1" | Select-Object -First 1)
    if ($banner -notmatch '14\.00\.50727\.762') {
        throw "The C++ compiler version is not the required 14.00.50727.762: $banner"
    }
}

function Ensure-Cargo {
    $cargoHome = if ($env:CARGO_HOME) { $env:CARGO_HOME } else { Join-Path $env:USERPROFILE '.cargo' }
    $cargoBin = Join-Path $cargoHome 'bin'
    $env:PATH = "$cargoBin;$env:PATH"

    if (-not (Get-Command cargo -ErrorAction SilentlyContinue) -or
        -not (Get-Command rustup -ErrorAction SilentlyContinue)) {
        Write-Host 'Rust/Cargo is missing; downloading and installing the official Rustup manager for this user.' -ForegroundColor Yellow
        $installer = Join-Path $downloadDir 'rustup-init-1.29.3.exe'
        $url = 'https://static.rust-lang.org/rustup/archive/1.29.3/x86_64-pc-windows-msvc/rustup-init.exe'
        Download-File -Url $url -Destination $installer
        Assert-Sha256 -Path $installer -Expected '38027d51d69a5d05493627a0634dbea52d6cd793c8f072d2373d3f4163eec7db'

        $install = Start-Process -FilePath $installer -ArgumentList @(
            '-y', '--profile', 'minimal', '--default-host', 'x86_64-pc-windows-gnu',
            '--default-toolchain', $rustToolchain
        ) -Wait -PassThru
        if ($install.ExitCode -ne 0) {
            throw "Rustup installation failed with exit code $($install.ExitCode)."
        }
        $env:PATH = "$cargoBin;$env:PATH"
    }

    $cargo = Get-Command cargo -ErrorAction SilentlyContinue
    $rustup = Get-Command rustup -ErrorAction SilentlyContinue
    if (-not $cargo -or -not $rustup) {
        throw 'Rustup completed but cargo/rustup is not available on PATH. Restart PowerShell and retry.'
    }

    $toolchains = & $rustup.Source toolchain list
    if ($LASTEXITCODE -ne 0) {
        throw 'Could not list installed Rust toolchains. See the rustup output above.'
    }
    $hasRustToolchain = @($toolchains | Where-Object { ($_ -split '\s+')[0] -eq $rustToolchain }).Count -gt 0
    if (-not $hasRustToolchain) {
        Write-Host "Installing Rust toolchain $rustToolchain ..."
        & $rustup.Source toolchain install $rustToolchain --profile minimal
        if ($LASTEXITCODE -ne 0) {
            throw "Could not install Rust toolchain $rustToolchain."
        }
    }

    & $rustup.Source run $rustToolchain rustc --version
    if ($LASTEXITCODE -ne 0) {
        Write-Host "Rust toolchain '$rustToolchain' is incomplete; reinstalling it." -ForegroundColor Yellow
        & $rustup.Source toolchain uninstall $rustToolchain
        if ($LASTEXITCODE -ne 0) {
            throw "Could not remove the incomplete Rust toolchain '$rustToolchain'."
        }
        & $rustup.Source toolchain install $rustToolchain --profile minimal
        if ($LASTEXITCODE -ne 0) {
            throw "Could not reinstall Rust toolchain '$rustToolchain'."
        }
        & $rustup.Source run $rustToolchain rustc --version
        if ($LASTEXITCODE -ne 0) {
            throw "Rust toolchain '$rustToolchain' is still not working after reinstallation."
        }
    }

    & $rustup.Source target add --toolchain $rustToolchain $rustTarget
    if ($LASTEXITCODE -ne 0) {
        throw "Could not install Rust target $rustTarget."
    }

    Ensure-GccToolchain
    $env:PATH = "$script:mingw64Bin;$script:mingw32Bin;$cargoBin;$env:PATH"
    $env:CARGO_TARGET_X86_64_PC_WINDOWS_GNU_LINKER = Join-Path $script:mingw64Bin 'x86_64-w64-mingw32-gcc.exe'
    $env:CARGO_TARGET_I686_PC_WINDOWS_GNU_LINKER = Join-Path $script:mingw32Bin 'i686-w64-mingw32-gcc.exe'

    $manifest = Join-Path $root 'tools\CertificationServer\Cargo.toml'
    Write-Host 'Checking and downloading locked CertificationServer crates ...'
    & $rustup.Source run $rustToolchain cargo fetch --manifest-path $manifest --target $rustTarget
    if ($LASTEXITCODE -ne 0) {
        throw 'Cargo could not download or verify the CertificationServer dependencies.'
    }
}

function Ensure-GccToolchain {
    $extractor = Join-Path $downloadDir "7zr-$sevenZipVersion.exe"
    $mingwRoot = Join-Path $root 'toolchain\mingw-gcc'
    $mingw64Bin = Join-Path $mingwRoot 'mingw64\bin'
    $mingw32Bin = Join-Path $mingwRoot 'mingw32\bin'
    $gccX64 = Join-Path $mingw64Bin 'x86_64-w64-mingw32-gcc.exe'
    $gccX86 = Join-Path $mingw32Bin 'i686-w64-mingw32-gcc.exe'
    $needsX64 = -not (Test-Path $gccX64) -or -not (Test-Path (Join-Path $mingw64Bin 'dlltool.exe'))
    $needsX86 = -not (Test-Path $gccX86) -or -not (Test-Path (Join-Path $mingw32Bin 'dlltool.exe'))
    if (-not $needsX64) {
        $libgccEhX64 = & $gccX64 '-print-file-name=libgcc_eh.a'
        $needsX64 = $LASTEXITCODE -ne 0 -or -not (Test-Path $libgccEhX64)
    }
    if (-not $needsX86) {
        $libgccEhX86 = & $gccX86 '-print-file-name=libgcc_eh.a'
        $needsX86 = $LASTEXITCODE -ne 0 -or -not (Test-Path $libgccEhX86)
    }

    if ($needsX64 -or $needsX86) {
        if (-not (Test-Path $extractor)) {
            $extractorUrl = "https://github.com/ip7z/7zip/releases/download/$sevenZipVersion/7zr.exe"
            Download-File -Url $extractorUrl -Destination $extractor
        }
        Assert-Sha256 -Path $extractor -Expected $sevenZipSha256

        New-Item -ItemType Directory -Force -Path $mingwRoot | Out-Null
        if ($needsX64) {
            Install-MinGWArchive -Name $mingwX64ArchiveName -ExpectedSha256 $mingwX64Sha256 -Destination $mingwRoot -Extractor $extractor
        }
        if ($needsX86) {
            Install-MinGWArchive -Name $mingwX86ArchiveName -ExpectedSha256 $mingwX86Sha256 -Destination $mingwRoot -Extractor $extractor
        }
    }

    foreach ($tool in @($gccX64, $gccX86, (Join-Path $mingw64Bin 'dlltool.exe'), (Join-Path $mingw32Bin 'dlltool.exe'))) {
        if (-not (Test-Path $tool)) {
            throw "The portable GCC package is missing required tool: $tool"
        }
    }
    $libgccEhX64 = & $gccX64 '-print-file-name=libgcc_eh.a'
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path $libgccEhX64)) {
        throw "The x64 GCC package is missing its Rust-required libgcc_eh.a runtime: $libgccEhX64"
    }
    $libgccEhX86 = & $gccX86 '-print-file-name=libgcc_eh.a'
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path $libgccEhX86)) {
        throw "The x86 GCC package is missing its Rust-required libgcc_eh.a runtime: $libgccEhX86"
    }
    $script:mingw64Bin = $mingw64Bin
    $script:mingw32Bin = $mingw32Bin
}

function Install-MinGWArchive {
    param(
        [string] $Name,
        [string] $ExpectedSha256,
        [string] $Destination,
        [string] $Extractor
    )

    $archive = Join-Path $downloadDir $Name
    $archiveValid = $false
    if (Test-Path $archive) {
        $archiveHash = (Get-FileHash -Path $archive -Algorithm SHA256).Hash.ToLowerInvariant()
        $archiveValid = $archiveHash -eq $ExpectedSha256
    }
    if (-not $archiveValid) {
        $url = "https://github.com/niXman/mingw-builds-binaries/releases/download/$mingwRelease/$Name"
        Download-File -Url $url -Destination $archive
    }
    Assert-Sha256 -Path $archive -Expected $ExpectedSha256
    & $Extractor x $archive "-o$Destination" -y
    if ($LASTEXITCODE -ne 0) {
        throw "Portable GCC extraction failed for $Name with exit code $LASTEXITCODE."
    }
}

function Find-DirectXLib {
    $candidates = New-Object System.Collections.ArrayList
    if ($env:DXSDK_LIB) { [void]$candidates.Add($env:DXSDK_LIB) }
    if ($env:DXSDK_DIR) { [void]$candidates.Add((Join-Path $env:DXSDK_DIR 'Lib\x86')) }
    [void]$candidates.Add((Join-Path $root 'toolchain\dxsdk\Lib\x86'))

    foreach ($programFiles in @($env:ProgramFiles, ${env:ProgramFiles(x86)})) {
        if (-not $programFiles) { continue }
        Get-ChildItem -Path $programFiles -Directory -Filter 'Microsoft DirectX SDK*' -ErrorAction Stop |
            ForEach-Object { [void]$candidates.Add((Join-Path $_.FullName 'Lib\x86')) }
    }

    foreach ($candidate in $candidates) {
        $libraries = @('d3d9.lib', 'd3dx9.lib', 'dsound.lib', 'dxguid.lib', 'ddraw.lib')
        if (@($libraries | Where-Object { -not (Test-Path (Join-Path $candidate $_)) }).Count -eq 0) {
            return (Resolve-Path $candidate).Path
        }
    }
    return $null
}

function Ensure-DirectX {
    Ensure-CppToolchain
    $sdkLib = Find-DirectXLib
    if (-not $sdkLib) {
        Write-Host 'DirectX SDK is missing. The August 2009 installer is about 580 MB.' -ForegroundColor Yellow
        $installer = Join-Path $downloadDir 'DXSDK_Aug09.exe'
        $expectedSha1 = '5b9b969ed7b6cf5534bb7350e44c09b3573b0e71'
        $cachedInstallerValid = $false
        if (Test-Path $installer) {
            $cachedSha1 = (Get-FileHash -Path $installer -Algorithm SHA1).Hash.ToLowerInvariant()
            $cachedSignature = Get-AuthenticodeSignature -FilePath $installer
            $cachedInstallerValid = $cachedSha1 -eq $expectedSha1 -and
                $cachedSignature.Status -eq 'Valid' -and
                $cachedSignature.SignerCertificate.Subject -match 'Microsoft'
        }
        if (-not $cachedInstallerValid) {
            Download-File -Url 'https://archive.org/download/dxsdk_aug09/DXSDK_Aug09.exe' -Destination $installer
        } else {
            Write-Host 'Reusing the cached DirectX SDK installer after verification.' -ForegroundColor Green
        }

        $actualSha1 = (Get-FileHash -Path $installer -Algorithm SHA1).Hash.ToLowerInvariant()
        if ($actualSha1 -ne $expectedSha1) {
            throw "DirectX SDK SHA-1 verification failed. Expected $expectedSha1, got $actualSha1."
        }
        $signature = Get-AuthenticodeSignature -FilePath $installer
        if ($signature.Status -ne 'Valid' -or $signature.SignerCertificate.Subject -notmatch 'Microsoft') {
            throw "DirectX SDK signature verification failed: $($signature.Status). The installer was not started."
        }
        Write-Host 'DirectX SDK hash and Microsoft Authenticode signature verified.' -ForegroundColor Green
        Write-Host 'The installer will open. Accept its license and install the DirectX Headers and Libs feature.' -ForegroundColor Yellow

        $install = Start-Process -FilePath $installer -Wait -PassThru
        if ($install.ExitCode -ne 0 -and $install.ExitCode -ne 3010) {
            throw "DirectX SDK installer exited with code $($install.ExitCode)."
        }
        $sdkLib = Find-DirectXLib
        if (-not $sdkLib) {
            $customLib = Read-Host 'SDK installed to a custom folder? Enter its Lib\x86 folder, or press Enter to stop'
            if ($customLib) {
                $required = @('d3d9.lib', 'd3dx9.lib', 'dsound.lib', 'dxguid.lib', 'ddraw.lib')
                if (@($required | Where-Object { -not (Test-Path (Join-Path $customLib $_)) }).Count -eq 0) {
                    $sdkLib = (Resolve-Path $customLib).Path
                }
            }
        }
        if (-not $sdkLib) {
            throw 'The required DirectX x86 libraries were not found after installation.'
        }
    }

    $env:DXSDK_LIB = $sdkLib
    Write-Host "DirectX libraries verified: $sdkLib" -ForegroundColor Green
}

function Ensure-ClientRequirements {
    Ensure-CppToolchain
    Ensure-DirectX
}

function Invoke-NMake {
    param(
        [string[]] $Targets,
        [string] $Output,
        [string] $DxSdkLib,
        [switch] $AgentXtrapDetectionOff,
        [switch] $Fast
    )

    $vcRoot = Join-Path $root 'toolchain\msvc8sp1\VC'
    $pathEntries = @(
        (Join-Path $vcRoot 'bin')
        (Join-Path $root 'toolchain\msvc8sp1\Common7\IDE')
        (Join-Path $vcRoot 'PlatformSDK\Bin')
    )
    $currentPath = @($env:PATH -split ';' | Where-Object { $_ })
    $env:PATH = (@($pathEntries + $currentPath | Select-Object -Unique) -join ';')
    $env:INCLUDE = @(
        (Join-Path $vcRoot 'include')
        (Join-Path $vcRoot 'atlmfc\include')
        (Join-Path $vcRoot 'PlatformSDK\Include')
    ) -join ';'
    $env:LIB = @(
        (Join-Path $vcRoot 'lib')
        (Join-Path $vcRoot 'atlmfc\lib')
        (Join-Path $vcRoot 'PlatformSDK\Lib')
    ) -join ';'
    $makeArguments = @($Targets) + "OUT=$Output"
    if ($DxSdkLib) { $makeArguments += "DXSDK_LIB=$DxSdkLib" }
    if ($Fast) { $makeArguments += 'FAST=1' }
    if ($AgentXtrapDetectionOff) { $makeArguments += 'AGENT_XTRAP_DETECTION_OFF=1' }
    if ($env:OPENVSRO_LAUNCHER_RES_FILE) {
        $makeArguments += "OPENVSRO_LAUNCHER_RES_FILE=$env:OPENVSRO_LAUNCHER_RES_FILE"
    }
    if ($env:OPENVSRO_CLIENT_RES_FILE) {
        $makeArguments += "OPENVSRO_CLIENT_RES_FILE=$env:OPENVSRO_CLIENT_RES_FILE"
    }
    & nmake @makeArguments
    if ($LASTEXITCODE -ne 0) {
        throw "Build failed for target(s): $($Targets -join ', ')"
    }
}

function Find-ServerConfigBlockRange {
    param(
        [string[]] $Lines,
        [string] $Block
    )

    $blockLine = -1
    for ($i = 0; $i -lt $Lines.Count; $i++) {
        if ($Lines[$i].Trim() -eq $Block) {
            $blockLine = $i
            break
        }
    }
    if ($blockLine -lt 0) {
        throw "The $Block block is missing from Server.cfg."
    }

    $openIndex = -1
    for ($i = $blockLine + 1; $i -lt $Lines.Count; $i++) {
        $line = $Lines[$i].Trim()
        if (-not $line -or $line.StartsWith('//')) {
            continue
        }
        if ($line -eq '{') {
            $openIndex = $i
        }
        break
    }
    if ($openIndex -lt 0) {
        throw "The opening brace for the $Block block is missing from Server.cfg."
    }

    $depth = 0
    for ($i = $openIndex; $i -lt $Lines.Count; $i++) {
        $code = ($Lines[$i] -split '//', 2)[0]
        $depth += [regex]::Matches($code, '\{').Count
        $depth -= [regex]::Matches($code, '\}').Count
        if ($depth -eq 0) {
            return [PSCustomObject]@{ OpenIndex = $openIndex; EndIndex = $i }
        }
    }
    throw "The $Block block is not closed in Server.cfg."
}

function Get-ServerConfigValue {
    param(
        [string] $Path,
        [string] $Block,
        [string] $Key
    )

    $encoding = [Text.Encoding]::GetEncoding(28591)
    $text = [IO.File]::ReadAllText($Path, $encoding)
    $lines = [regex]::Split($text, "\r\n|\n|\r")
    $range = Find-ServerConfigBlockRange -Lines $lines -Block $Block
    $pattern = '^\s*' + [regex]::Escape($Key) + '\s+"([^"]*)"'
    for ($i = $range.OpenIndex + 1; $i -lt $range.EndIndex; $i++) {
        $code = ($lines[$i] -split '//', 2)[0]
        $match = [regex]::Match($code, $pattern)
        if ($match.Success) {
            return $match.Groups[1].Value
        }
    }
    return $null
}

function Set-ServerConfigValue {
    param(
        [string] $Path,
        [string] $Block,
        [string] $Key,
        [string] $Value
    )

    if ($Value.Contains('"') -or $Value.Contains("`r") -or $Value.Contains("`n")) {
        throw "The value for $Key contains characters that cannot be written to Server.cfg."
    }

    $encoding = [Text.Encoding]::GetEncoding(28591)
    $text = [IO.File]::ReadAllText($Path, $encoding)
    $newline = if ($text.Contains("`r`n")) { "`r`n" } else { "`n" }
    $lines = New-Object 'System.Collections.Generic.List[string]'
    foreach ($line in [regex]::Split($text, "\r\n|\n|\r")) {
        [void]$lines.Add($line)
    }
    $range = Find-ServerConfigBlockRange -Lines $lines.ToArray() -Block $Block
    $pattern = '^\s*' + [regex]::Escape($Key) + '\s+"([^"]*)"'
    $found = -1
    for ($i = $range.OpenIndex + 1; $i -lt $range.EndIndex; $i++) {
        $code = ($lines[$i] -split '//', 2)[0]
        if ([regex]::IsMatch($code, $pattern)) {
            $found = $i
            break
        }
    }

    $entry = "`t$($Key.PadRight(31)) `"$Value`""
    if ($found -ge 0) {
        $lines[$found] = $entry
    } else {
        $lines.Insert($range.EndIndex, $entry)
    }
    [IO.File]::WriteAllText($Path, [string]::Join($newline, $lines.ToArray()), $encoding)
}

function Test-ServerConfigKey {
    param(
        [string] $Key,
        [string] $Value
    )

    if ([string]::IsNullOrWhiteSpace($Value) -or $Value -match '^Your_.*_Here$') {
        return $false
    }
    if ($Key -eq 'SilkDataHashKey') {
        return $Value.Length -ge 8 -and $Value -cmatch '^[\x21-\x7E]+$' -and
            -not $Value.Contains('"') -and -not $Value.Contains('\')
    }
    if ($Key -eq 'CertifyUserKey') {
        return $Value -cmatch '^[A-Za-z0-9]+$'
    }
    return $false
}

function Publish-ServerConfiguration {
    Prepare-OriginalInputs
    $source = Join-Path $root 'Server.cfg'
    if (-not (Test-Path -LiteralPath $source)) {
        throw "Server configuration template is missing: $source"
    }

    $binDir = Join-Path $root "$serverOut\bin"
    $distributionDir = Join-Path $root 'dist_out\server'
    New-Item -ItemType Directory -Force -Path $binDir, $distributionDir | Out-Null
    $temporaryConfig = Join-Path $binDir 'Server.cfg.building'
    $serverConfig = Join-Path $binDir 'Server.cfg'
    $distributionConfig = Join-Path $distributionDir 'Server.cfg'
    Copy-Item -LiteralPath $source -Destination $temporaryConfig -Force

    try {
        $keysConfig = Join-Path $originalInputDir 'ServerKeys.cfg'
        $keys = @(
            @{ ConfigBlock = 'SR_GameServer'; Name = 'SilkDataHashKey' },
            @{ ConfigBlock = 'GatewayServer'; Name = 'CertifyUserKey' }
        )
        foreach ($key in $keys) {
            $value = Get-ServerConfigValue -Path $keysConfig -Block $key.ConfigBlock -Key $key.Name
            if (-not (Test-ServerConfigKey -Key $key.Name -Value $value)) {
                throw "The cached $($key.Name) in build\inputs\ServerKeys.cfg is missing or invalid. Re-run Build.ps1 with -Originals to refresh original inputs."
            }
            Set-ServerConfigValue -Path $temporaryConfig -Block $key.ConfigBlock `
                -Key $key.Name -Value $value
        }
        Copy-Item -LiteralPath $temporaryConfig -Destination $serverConfig -Force
        Copy-Item -LiteralPath $temporaryConfig -Destination $distributionConfig -Force
        Write-Host 'Published Server.cfg beside the server binaries and in dist_out\server.' -ForegroundColor Green
    } finally {
        if (Test-Path -LiteralPath $temporaryConfig) {
            Remove-Item -LiteralPath $temporaryConfig -Force
        }
    }
}

function Publish-BuildOutputs {
    param(
        [ValidateSet('server', 'client')]
        [string] $Category,
        [object[]] $Files
    )

    $buildDir = if ($Category -eq 'server') { $serverOut } else { $clientOut }
    $sourceDir = Join-Path $root "$buildDir\bin"
    $destinationDir = Join-Path $root "dist_out\$Category"
    New-Item -ItemType Directory -Force -Path $destinationDir | Out-Null

    foreach ($file in $Files) {
        $source = Join-Path $sourceDir $file.Source
        if (-not (Test-Path $source)) {
            throw "Expected build output is missing: $source"
        }
        Copy-Item -LiteralPath $source -Destination (Join-Path $destinationDir $file.Output) -Force
    }
}

function Build-CertificationServer {
    Ensure-Cargo
    $manifest = Join-Path $root 'tools\CertificationServer\Cargo.toml'
    $targetDir = Join-Path $root 'build\server\cargo'
    $binary = Join-Path $targetDir "$rustTarget\release\CertificationServer.exe"
    $binDir = Join-Path $root 'build\server\bin'
    $rustup = Get-Command rustup -ErrorAction SilentlyContinue
    if (-not $rustup) {
        throw 'Rustup is unavailable after prerequisite setup.'
    }

    & $rustup.Source run $rustToolchain cargo build --release --target $rustTarget `
        --manifest-path $manifest --target-dir $targetDir
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path $binary)) {
        throw 'CertificationServer build failed. See the Cargo output above.'
    }
    New-Item -ItemType Directory -Force -Path $binDir | Out-Null
    Copy-Item -Path $binary -Destination (Join-Path $binDir 'CertificationServer.exe') -Force
    Publish-BuildOutputs -Category server -Files @(
        @{ Source = 'CertificationServer.exe'; Output = 'CertificationServer.exe' }
    )
    $config = Join-Path $root 'tools\CertificationServer\Config\Certification.example.xml'
    if (-not (Test-Path $config)) {
        throw "CertificationServer example configuration is missing: $config"
    }
    $configDirs = @(
        (Join-Path $binDir 'Config'),
        (Join-Path $root 'dist_out\server\Config')
    )
    foreach ($configDir in $configDirs) {
        New-Item -ItemType Directory -Force -Path $configDir | Out-Null
        $outputConfig = Join-Path $configDir 'Certification.xml'
        if (-not (Test-Path -LiteralPath $outputConfig)) {
            Copy-Item -LiteralPath $config -Destination $outputConfig
        }
    }
    Write-Host "Created $binDir\CertificationServer.exe and its Config\Certification.xml" `
        -ForegroundColor Green
}

function Build-Servers {
    Prepare-OriginalInputs
    Ensure-CppToolchain
    Ensure-Cargo
    Invoke-NMake -Targets @('servers', 'gameserver', 'gfxfilemanager') -Output $serverOut -Fast:$Fast
    Build-CertificationServer
    Publish-BuildOutputs -Category server -Files $serverDistribution
    if (-not $NoOriginals) {
        Publish-ServerConfiguration
    }
}

function Build-Clients {
    Prepare-OriginalInputs
    Ensure-ClientRequirements
    $serverGfx = Join-Path $root "$serverOut\bin\GFXFileManager.dll"
    if (Test-Path $serverGfx) {
        Invoke-NMake -Targets @('gfxfilemanager') -Output $serverOut -Fast:$Fast
        Invoke-NMake -Targets @('launcher', 'client') -Output $clientOut -DxSdkLib $env:DXSDK_LIB -Fast:$Fast
        $clientBin = Join-Path $root "$clientOut\bin"
        New-Item -ItemType Directory -Force -Path $clientBin | Out-Null
        Copy-Item -LiteralPath $serverGfx -Destination (Join-Path $clientBin 'GFXFileManager.dll') -Force
    } else {
        Invoke-NMake -Targets @('gfxfilemanager', 'launcher', 'client') -Output $clientOut -DxSdkLib $env:DXSDK_LIB -Fast:$Fast
    }
    Publish-BuildOutputs -Category client -Files $clientDistribution
}

function Build-One {
    param([string] $Name)

    $targets = @{
        'AgentServer.exe' = 'agent'
        'DownloadServer.exe' = 'download'
        'FarmManager.exe' = 'farm'
        'GatewayServer.exe' = 'gateway'
        'GlobalManager.exe' = 'global'
        'MachineManager.exe' = 'machine'
        'SR_GameServer.exe' = 'gameserver'
        'SR_ShardManager.exe' = 'shard'
        'Silkroad.exe' = 'launcher'
        'SRO_Client.exe' = 'client'
        'GFXFileManager.dll' = 'gfxfilemanager'
    }

    if ($Name -eq 'CertificationServer.exe') {
        Prepare-OriginalInputs
        Build-CertificationServer
        if (-not $NoOriginals) {
            Publish-ServerConfiguration
        }
        return
    }

    $target = $targets[$Name]
    if (-not $target) {
        throw "Unknown build target: $Name"
    }
    Prepare-OriginalInputs
    if ($Name -eq 'SRO_Client.exe') {
        Ensure-ClientRequirements
        Invoke-NMake -Targets @($target) -Output $clientOut -DxSdkLib $env:DXSDK_LIB -Fast:$Fast
        Publish-BuildOutputs -Category client -Files @(
            @{ Source = 'sro_client.exe'; Output = 'SRO_Client.exe' }
        )
    } elseif ($Name -eq 'Silkroad.exe' -or $Name -eq 'GFXFileManager.dll') {
        Ensure-CppToolchain
        Invoke-NMake -Targets @($target) -Output $clientOut -Fast:$Fast
        Publish-BuildOutputs -Category client -Files @(
            @{ Source = $Name; Output = $Name }
        )
    } else {
        Ensure-CppToolchain
        $targets = @($target)
        $files = @(@{ Source = $Name; Output = $Name })
        if ($Name -eq 'SR_GameServer.exe') {
            $targets += 'gfxfilemanager'
            $files += @{ Source = 'GFXFileManager.dll'; Output = 'GFXFileManager.dll' }
        }
        Invoke-NMake -Targets $targets -Output $serverOut -Fast:$Fast
        Publish-BuildOutputs -Category server -Files $files
        if (-not $NoOriginals) {
            Publish-ServerConfiguration
        }
    }
}

function Remove-BuildOutputs {
    foreach ($relativePath in @(
        'build\obj', 'build\lib', 'build\bin', 'build\server', 'build\client', 'build\fast'
    )) {
        $path = Join-Path $root $relativePath
        if (Test-Path -LiteralPath $path) {
            Remove-Item -LiteralPath $path -Recurse -Force
        }
    }
}

function Invoke-SelectedTarget {
    if ($Target -eq 'menu' -and ($NoOriginals -or $Clean -or $AgentXtrapDetectionOff)) {
        throw 'Command-line build switches require -Target.'
    }
    if ($Target -ne 'menu' -and $Originals -and $NoOriginals) {
        throw '-NoOriginals cannot be used together with -Originals.'
    }
    if ($Target -eq 'menu') {
        return $false
    }
    if ($AgentXtrapDetectionOff -and $Target -ne 'agent') {
        throw '-AgentXtrapDetectionOff can only be used with -Target agent.'
    }

    if ($Clean -and $Target -ne 'clean') {
        Remove-BuildOutputs
    }

    switch ($Target) {
        'setup' {
            Ensure-CppToolchain
            Write-Host 'The C++ toolchain is ready.' -ForegroundColor Green
        }
        'clean' {
            Remove-BuildOutputs
            Write-Host 'Generated build outputs were removed; cached original inputs were kept.' `
                -ForegroundColor Green
        }
        'all' {
            Ensure-CppToolchain
            Invoke-NMake -Targets @('all') -Output $(if ($Fast) { 'build\fast' } else { 'build' }) -Fast:$Fast
        }
        'client_lib' {
            Ensure-CppToolchain
            Invoke-NMake -Targets @('client_lib') -Output $(if ($Fast) { 'build\fast' } else { 'build' }) -Fast:$Fast
        }
        'release' {
            Ensure-CppToolchain
            Invoke-NMake -Targets @('servers', 'gameserver', 'gfxfilemanager') `
                -Output $serverOut -Fast:$Fast
            Publish-BuildOutputs -Category server -Files $serverDistribution
        }
        'servers' {
            Build-Servers
        }
        'clients' {
            Build-Clients
        }
        'everything' {
            Prepare-OriginalInputs
            Ensure-CppToolchain
            Ensure-Cargo
            Ensure-ClientRequirements
            Build-Servers
            Build-Clients
        }
        default {
            $programs = @{
                certificationserver = 'CertificationServer.exe'
                agent = 'AgentServer.exe'
                download = 'DownloadServer.exe'
                farm = 'FarmManager.exe'
                gateway = 'GatewayServer.exe'
                global = 'GlobalManager.exe'
                machine = 'MachineManager.exe'
                gameserver = 'SR_GameServer.exe'
                shard = 'SR_ShardManager.exe'
                launcher = 'Silkroad.exe'
                client = 'SRO_Client.exe'
                gfxfilemanager = 'GFXFileManager.dll'
            }
            if ($Target -eq 'agent' -and $AgentXtrapDetectionOff) {
                Prepare-OriginalInputs
                Ensure-CppToolchain
                Invoke-NMake -Targets @('agent') -Output $serverOut `
                    -AgentXtrapDetectionOff -Fast:$Fast
                Publish-BuildOutputs -Category server -Files @(
                    @{ Source = 'AgentServer.exe'; Output = 'AgentServer.exe' }
                )
                if (-not $NoOriginals) {
                    Publish-ServerConfiguration
                }
            } else {
                Build-One -Name $programs[$Target]
            }
        }
    }
    return $true
}

function Show-ProgramMenu {
    $programs = @(
        'CertificationServer.exe',
        'AgentServer.exe',
        'DownloadServer.exe',
        'FarmManager.exe',
        'GatewayServer.exe',
        'GlobalManager.exe',
        'MachineManager.exe',
        'SR_GameServer.exe',
        'SR_ShardManager.exe',
        'Silkroad.exe (Launcher)',
        'SRO_Client.exe',
        'GFXFileManager.dll'
    )

    Write-Host ''
    Write-Host 'Choose one program to build:'
    for ($index = 0; $index -lt $programs.Count; $index++) {
        Write-Host ('  {0}. {1}' -f ($index + 1), $programs[$index])
    }
    Write-Host '  0. Back'
    $choice = Read-Host 'Selection'
    if ($choice -eq '0') { return }
    if ($choice -notmatch '^\d+$' -or [int]$choice -lt 1 -or [int]$choice -gt $programs.Count) {
        Write-Host 'Invalid selection.' -ForegroundColor Yellow
        return
    }

    $name = $programs[[int]$choice - 1] -replace ' \(Launcher\)$', ''
    Build-One -Name $name
}

try {
    if (Invoke-SelectedTarget) {
        if ($Target -notin @('setup', 'clean', 'all', 'client_lib')) {
            Write-Host "Server distribution: $root\dist_out\server" -ForegroundColor DarkGray
            Write-Host "Client distribution: $root\dist_out\client" -ForegroundColor DarkGray
        }
        return
    }

    while ($true) {
        Write-Host ''
        Write-Host 'OpenVSRO build menu' -ForegroundColor Cyan
        Write-Host '  1. Build all servers'
        Write-Host '  2. Build all client files'
        Write-Host '  3. Build everything'
        Write-Host '  4. Choose one program'
        Write-Host '  0. Exit'
        $selection = Read-Host 'Selection'

        switch ($selection) {
            '1' { Build-Servers }
            '2' { Build-Clients }
            '3' {
                Prepare-OriginalInputs
                Ensure-CppToolchain
                Ensure-Cargo
                Ensure-ClientRequirements
                Build-Servers
                Build-Clients
            }
            '4' { Show-ProgramMenu }
            '0' { break }
            default { Write-Host 'Invalid selection.' -ForegroundColor Yellow }
        }

        if ($selection -eq '0') { break }
        Write-Host ''
        Write-Host "Server distribution: $root\dist_out\server" -ForegroundColor DarkGray
        Write-Host "Client distribution: $root\dist_out\client" -ForegroundColor DarkGray
    }
} catch {
    Write-Host ''
    Write-Host $_.Exception.Message -ForegroundColor Red
    exit 1
}
