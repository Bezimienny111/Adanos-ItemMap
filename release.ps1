param([string]$Sdk="$PSScriptRoot\..\Adanos-Core\sdk",[string]$OutDir="$PSScriptRoot\dist",
      [ValidatePattern('^[0-9]+\.[0-9]+\.[0-9]+$')][string]$Version='0.1.9')
$ErrorActionPreference='Stop'
& "$PSScriptRoot\build.ps1" -Sdk $Sdk
. "$Sdk\Pack.ps1"
New-AdanosArchive $OutDir "Adanos-ItemMap-$Version" @{
    'AdanosPlugins/ItemMap.dll'="$PSScriptRoot\build\ItemMap.dll"
    'ItemMap.ini.example'="$PSScriptRoot\ItemMap.ini"
    'AdanosDocs/Detour-LICENSE.txt'="$PSScriptRoot\Detour-LICENSE.txt"
    'AdanosDocs/ItemMap.md'="$PSScriptRoot\README.md"
}
