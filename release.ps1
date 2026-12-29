# SPDX-License-Identifier: MPL-2.0
param([string]$Sdk="$PSScriptRoot\..\Adanos-Core\sdk",[string]$OutDir="$PSScriptRoot\dist",
      [ValidatePattern('^[0-9]+\.[0-9]+\.[0-9]+$')][string]$Version='0.1.10')
$ErrorActionPreference='Stop'
& "$PSScriptRoot\build.ps1" -Sdk $Sdk
. "$Sdk\Pack.ps1"
New-AdanosArchive $OutDir "Adanos-ItemMap-$Version" @{
    'AdanosDocs/ItemMap-LICENSE.txt'="$PSScriptRoot\LICENSE"
    'AdanosPlugins/ItemMap.dll'="$PSScriptRoot\build\ItemMap.dll"
    'ItemMap.ini.example'="$PSScriptRoot\ItemMap.ini"
    'AdanosDocs/Detour-LICENSE.txt'="$PSScriptRoot\third_party\Detour-LICENSE.txt"
    'AdanosDocs/ItemMap.md'="$PSScriptRoot\README.md"
}
