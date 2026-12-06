[CmdletBinding()]
param(
    [Parameter(Mandatory)][string[]]$InputFiles,
    [Parameter(Mandatory)][string]$OutputFile
)

# Parse metadata and method bodies only. Do not load or execute input assemblies.
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$getTokenMethod = [System.Reflection.Metadata.Ecma335.MetadataTokens].GetMethod('GetToken', [type[]]@([System.Reflection.Metadata.EntityHandle]))

function Get-EntityToken([System.Reflection.Metadata.EntityHandle]$Handle) {
    return [int]$getTokenMethod.Invoke($null, [object[]]@($Handle))
}

function Get-TypeLabel($Metadata, [int]$Token) {
    $row = $Token -band 0x00ffffff
    switch (($Token -shr 24) -band 0xff) {
        1 { $item = $Metadata.GetTypeReference([System.Reflection.Metadata.Ecma335.MetadataTokens]::TypeReferenceHandle($row)) }
        2 { $item = $Metadata.GetTypeDefinition([System.Reflection.Metadata.Ecma335.MetadataTokens]::TypeDefinitionHandle($row)) }
        default { return ('0x{0:X8}' -f $Token) }
    }
    $ns = $Metadata.GetString($item.Namespace)
    $name = $Metadata.GetString($item.Name)
    if ($ns) { return "$ns.$name" }
    return $name
}

function Get-TokenLabel($Metadata, [int]$Token) {
    $row = $Token -band 0x00ffffff
    switch (($Token -shr 24) -band 0xff) {
        0x70 { return $Metadata.GetUserString([System.Reflection.Metadata.Ecma335.MetadataTokens]::UserStringHandle($row)) }
        0x06 {
            $item = $Metadata.GetMethodDefinition([System.Reflection.Metadata.Ecma335.MetadataTokens]::MethodDefinitionHandle($row))
            $ownerToken = Get-EntityToken $item.GetDeclaringType()
            return ((Get-TypeLabel $Metadata $ownerToken) + '::' + $Metadata.GetString($item.Name))
        }
        0x04 {
            $item = $Metadata.GetFieldDefinition([System.Reflection.Metadata.Ecma335.MetadataTokens]::FieldDefinitionHandle($row))
            $ownerToken = Get-EntityToken $item.GetDeclaringType()
            return ((Get-TypeLabel $Metadata $ownerToken) + '::' + $Metadata.GetString($item.Name))
        }
        0x0a {
            $item = $Metadata.GetMemberReference([System.Reflection.Metadata.Ecma335.MetadataTokens]::MemberReferenceHandle($row))
            $ownerToken = Get-EntityToken $item.Parent
            return ((Get-TypeLabel $Metadata $ownerToken) + '::' + $Metadata.GetString($item.Name))
        }
        default { return ('0x{0:X8}' -f $Token) }
    }
}

$opcodes = @{}
foreach ($field in [System.Reflection.Emit.OpCodes].GetFields([Reflection.BindingFlags]'Public,Static')) {
    if ($field.FieldType -eq [System.Reflection.Emit.OpCode]) {
        $op = $field.GetValue($null)
        $opcodes[([int]$op.Value -band 0xffff)] = $op
    }
}

function Read-MethodIL($Metadata, [byte[]]$Bytes) {
    $cursor = 0
    while ($cursor -lt $Bytes.Length) {
        $start = $cursor
        $code = [int]$Bytes[$cursor++]
        if ($code -eq 0xfe) { $code = 0xfe00 -bor [int]$Bytes[$cursor++] }
        if (-not $opcodes.ContainsKey($code)) { throw "Unknown IL opcode at $start" }
        $op = $opcodes[$code]
        $operand = $null
        switch ($op.OperandType.ToString()) {
            'InlineNone' {}
            'ShortInlineI' { $operand = [int]$Bytes[$cursor++]; if ($operand -gt 127) { $operand -= 256 } }
            'ShortInlineVar' { $operand = [int]$Bytes[$cursor++] }
            'InlineVar' { $operand = [BitConverter]::ToUInt16($Bytes, $cursor); $cursor += 2 }
            'InlineI' { $operand = [BitConverter]::ToInt32($Bytes, $cursor); $cursor += 4 }
            'InlineI8' { $operand = [BitConverter]::ToInt64($Bytes, $cursor); $cursor += 8 }
            'ShortInlineR' { $operand = [BitConverter]::ToSingle($Bytes, $cursor); $cursor += 4 }
            'InlineR' { $operand = [BitConverter]::ToDouble($Bytes, $cursor); $cursor += 8 }
            'ShortInlineBrTarget' {
                $delta = [int]$Bytes[$cursor++]; if ($delta -gt 127) { $delta -= 256 }
                $operand = ('IL_{0:X4}' -f ($cursor + $delta))
            }
            'InlineBrTarget' { $delta = [BitConverter]::ToInt32($Bytes, $cursor); $cursor += 4; $operand = ('IL_{0:X4}' -f ($cursor + $delta)) }
            'InlineSwitch' {
                $count = [BitConverter]::ToInt32($Bytes, $cursor); $cursor += 4
                if ($count -lt 0 -or $cursor + 4 * $count -gt $Bytes.Length) { throw 'Invalid IL switch' }
                $end = $cursor + 4 * $count
                $operand = @(for ($i = 0; $i -lt $count; $i++) { ('IL_{0:X4}' -f ($end + [BitConverter]::ToInt32($Bytes, $cursor))); $cursor += 4 })
            }
            { $_ -in 'InlineString','InlineMethod','InlineField','InlineType','InlineTok','InlineSig' } {
                $token = [BitConverter]::ToInt32($Bytes, $cursor); $cursor += 4
                $operand = [ordered]@{ Token = ('0x{0:X8}' -f $token); Label = Get-TokenLabel $Metadata $token }
            }
            default { throw "Unsupported IL operand type: $($op.OperandType)" }
        }
        if ($cursor -gt $Bytes.Length) { throw 'IL operand exceeds method body' }
        [ordered]@{ Offset = ('IL_{0:X4}' -f $start); OpCode = $op.Name; Operand = $operand }
    }
}

$reports = foreach ($inputPath in $InputFiles) {
    $resolved = (Resolve-Path -LiteralPath $inputPath).Path
    $stream = [IO.File]::OpenRead($resolved)
    $reader = $null
    try {
        $reader = [System.Reflection.PortableExecutable.PEReader]::new($stream)
        if (-not $reader.HasMetadata) { throw "Not a managed PE: $resolved" }
        $metadata = [System.Reflection.Metadata.PEReaderExtensions]::GetMetadataReader($reader)
        $assembly = $metadata.GetAssemblyDefinition()
        $selected = foreach ($handle in $metadata.TypeDefinitions) {
            $definition = $metadata.GetTypeDefinition($handle)
            $typeName = $metadata.GetString($definition.Name)
            if ($typeName -notmatch '^(MainWindow|SettingsWindow|EngineSettingViewModel|EngineSettingBaseViewModel|DisplaySettingsControl|DisplaySettingsBase|OtherAppGameSetting|EngineSettingsConfiguration|EngineSettingsBase|EngineSettingsModel|BluestacksUIColor|RegistryManager|RegistryUtils|Utils|TopBar)$') { continue }
            $methods = foreach ($methodHandle in $definition.GetMethods()) {
                $method = $metadata.GetMethodDefinition($methodHandle)
                $methodName = $metadata.GetString($method.Name)
                if ($methodName -notmatch '^(SetWindowTitle|GetDisplayName|Save|SaveDisplaySetting|SaveEngineSettings|GetEngineSettingsData|GetEngineView|GetUserControl|GetGameSettingView|ChangeSettingsTab|CreateAllButtons|UpdateSettingsListAndStartTabForCustomOEMs|GetDpiFromBootParameters|SetDPIInBootParameters|GetDPI|UpdateFrontendAppTitle|InitMouseSenstivity|HasMouseSenstivityChanged|\.ctor)$') { continue }
                $instructions = @()
                if ($method.RelativeVirtualAddress -ne 0) {
                    $body = [System.Reflection.Metadata.PEReaderExtensions]::GetMethodBody($reader, $method.RelativeVirtualAddress)
                    $instructions = @(Read-MethodIL $metadata $body.GetILBytes())
                }
                [ordered]@{ Name = $methodName; Token = ('0x{0:X8}' -f (Get-EntityToken $methodHandle)); IL = $instructions }
            }
            [ordered]@{ Namespace = $metadata.GetString($definition.Namespace); Name = $typeName; Methods = @($methods) }
        }
        [ordered]@{
            File = $resolved
            Sha256 = (Get-FileHash -LiteralPath $resolved -Algorithm SHA256).Hash
            Assembly = $metadata.GetString($assembly.Name)
            Version = $assembly.Version.ToString()
            Machine = $reader.PEHeaders.CoffHeader.Machine.ToString()
            CorFlags = $reader.PEHeaders.CorHeader.Flags.ToString()
            Types = @($selected)
        }
    }
    finally { if ($reader) { $reader.Dispose() }; $stream.Dispose() }
}

$destination = [IO.Path]::GetFullPath($OutputFile)
[IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($destination)) | Out-Null
$reports | ConvertTo-Json -Depth 30 | Set-Content -LiteralPath $destination -Encoding utf8
Write-Output "Wrote static assembly inspection: $destination"
