# SPDX-License-Identifier: MPL-2.0
param([string]$Sdk="$PSScriptRoot\..\Adanos-Core\sdk",[string]$GameRoot)
$ErrorActionPreference='Stop'
& "$Sdk\build.ps1" -Root $PSScriptRoot -Name ItemMap
Push-Location "$PSScriptRoot\build"
try {
    & cl /nologo /std:c++20 /utf-8 /O2 /MD /W4 /WX /EHsc /DUNICODE /D_UNICODE /DNOMINMAX /DDT_POLYREF64 "/I$Sdk" /Irecastnavigation-1.6.0\Detour\Include ..\TrailTests.cpp detour64.lib gdiplus.lib user32.lib
    if ($LASTEXITCODE) {throw 'Trail tests build failed'}
    if ($GameRoot) { & .\TrailTests.exe $GameRoot } else { & .\TrailTests.exe }
    if ($LASTEXITCODE) {throw 'Trail tests failed'}
} finally { Pop-Location }
