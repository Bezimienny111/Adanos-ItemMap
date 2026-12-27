# SPDX-License-Identifier: MPL-2.0
# Called from the ItemMap build directory with the x64 MSVC environment active.
$source='recastnavigation-1.6.0'
$archive="$source.tar.gz"
if (!(Test-Path -LiteralPath $archive)) {
    Invoke-WebRequest -UseBasicParsing -Uri 'https://codeload.github.com/recastnavigation/recastnavigation/tar.gz/refs/tags/v1.6.0' -OutFile $archive
}
if ((Get-FileHash -LiteralPath $archive).Hash -ne 'D48CA0121962FA0639502C0F56C4E3AE72F98E55D88727225444F500775C0074') {
    throw 'Unexpected Detour 1.6.0 source archive'
}
if (!(Test-Path -LiteralPath "$source\Detour\Include\DetourNavMesh.h")) {
    & tar -xf $archive "$source/Detour" "$source/License.txt"
    if ($LASTEXITCODE) {throw 'Cannot unpack Detour'}
}
if (!(Test-Path -LiteralPath 'detour64.lib')) {
    $units='DetourAlloc','DetourAssert','DetourCommon','DetourNavMesh','DetourNavMeshQuery','DetourNode'
    & cl /nologo /O2 /MD /EHsc /DNDEBUG /DDT_POLYREF64 "/I$source\Detour\Include" /c ($units | ForEach-Object {"$source\Detour\Source\$_.cpp"})
    if ($LASTEXITCODE) {throw 'Detour compilation failed'}
    & lib /nologo /OUT:detour64.lib ($units | ForEach-Object {"$_.obj"})
    if ($LASTEXITCODE) {throw 'Detour library failed'}
}
