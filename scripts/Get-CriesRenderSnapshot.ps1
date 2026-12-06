[CmdletBinding()]
param()
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
Import-Module (Join-Path $PSScriptRoot 'Cries.Runtime.psm1') -Force
$inventory=Get-CriesRuntimeInventory
$plan=Get-CriesLaunchPlan -Inventory $inventory
if($plan.Status -ne 'Ready'){throw ('Cannot identify render target: '+$plan.Status)}
$hive=[Microsoft.Win32.RegistryKey]::OpenBaseKey([Microsoft.Win32.RegistryHive]::LocalMachine,[Microsoft.Win32.RegistryView]::Registry64)
$guest=$null;$config=$null;$frame=$null
try{
    $guest=$hive.OpenSubKey(('SOFTWARE\BlueStacks_bgp64\Guests\'+$plan.Instance),$false)
    $config=$guest.OpenSubKey('Config',$false);$frame=$guest.OpenSubKey('FrameBuffer\0',$false)
    $mode=[int]$config.GetValue('GlMode')
    $boot=[regex]::Matches([string]$guest.GetValue('BootParameters'),'(?:^|\s)GlMode=(\d+)(?=\s|$)')
    [pscustomobject]@{
        BaseVersion=$inventory.Version;Instance=$plan.Instance;AbiValue=7
        EngineMode=$mode;BootEngineMode=if($boot.Count -eq 1){[int]$boot[0].Groups[1].Value}else{$null}
        NativeBackend=if($mode -eq 1){'HD-OpenGl-Native.dll'}elseif($mode -eq 2){'libOpenglRender.dll'}else{'Unknown'}
        GraphicsRenderMode=$config.GetValue('GlRenderMode')
        AstcOption=$guest.GetValue('ASTCOption');HardwareAstcReported=$guest.GetValue('IsHardwareAstcSupported')
        GuestWidth=$frame.GetValue('GuestWidth');GuestHeight=$frame.GetValue('GuestHeight')
        ConfiguredFps=$config.GetValue('FPS');MemoryMB=$guest.GetValue('Memory');VCPUs=$config.GetValue('VCPUs')
        Scope='Emulator render configuration only; no Windows settings modified'
    }
}finally{if($null -ne $frame){$frame.Dispose()};if($null -ne $config){$config.Dispose()};if($null -ne $guest){$guest.Dispose()};$hive.Dispose()}
