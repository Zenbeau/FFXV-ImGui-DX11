[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'
$repoRoot = $PSScriptRoot
$solution = Join-Path $repoRoot 'FFXV-ImGui-DX11.sln'
$tempRoot = Join-Path $repoRoot 'build\msbuild-temp'
New-Item -ItemType Directory -Path $tempRoot -Force | Out-Null
$intermediateRoot = Join-Path $tempRoot ("intermediates-{0}" -f [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $intermediateRoot -Force | Out-Null

$msbuild = 'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe'
if (-not (Test-Path -LiteralPath $msbuild)) {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (-not (Test-Path -LiteralPath $vswhere)) {
        throw 'Could not locate MSBuild or vswhere.exe.'
    }
    $installation = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild -property installationPath
    if (-not $installation) {
        throw 'Visual Studio with MSBuild is not installed.'
    }
    $msbuild = Join-Path $installation 'MSBuild\Current\Bin\MSBuild.exe'
}

# Some hosts provide both Path and PATH. .NET's case-insensitive environment
# dictionary rejects that duplicate before MSBuild reaches the project. Start
# MSBuild with one normalized copy of every inherited variable.
$environment = [System.Collections.Generic.Dictionary[string,string]]::new(
    [System.StringComparer]::OrdinalIgnoreCase)
foreach ($item in Get-ChildItem Env:) {
    $environment[$item.Name.ToUpperInvariant()] = $item.Value
}
$environment['TEMP'] = $tempRoot
$environment['TMP'] = $tempRoot

$startInfo = [System.Diagnostics.ProcessStartInfo]::new()
$startInfo.FileName = $msbuild
$startInfo.WorkingDirectory = $repoRoot
$startInfo.UseShellExecute = $false
$startInfo.ArgumentList.Add($solution)
$startInfo.ArgumentList.Add('/m')
$startInfo.ArgumentList.Add('/nr:false')
$startInfo.ArgumentList.Add('/t:Build')
$startInfo.ArgumentList.Add('/p:Configuration=Release')
$startInfo.ArgumentList.Add('/p:Platform=x64')
$startInfo.ArgumentList.Add("/p:IntDir=$intermediateRoot\")
$startInfo.Environment.Clear()
foreach ($item in $environment.GetEnumerator()) {
    $startInfo.Environment[$item.Key] = $item.Value
}

$process = [System.Diagnostics.Process]::Start($startInfo)
$process.WaitForExit()
exit $process.ExitCode
