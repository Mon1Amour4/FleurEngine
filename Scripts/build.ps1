#Requires -Version 7.0
[CmdletBinding()]
param(
    [string]$BuildDirectory = 'Build/x64',
    [string]$Configuration = 'Debug',
    [string[]]$Target = @('Sandbox'),
    [ValidateRange(1, 256)]
    [int]$Jobs = 4
)

$ErrorActionPreference = 'Stop'
$buildInfo = [System.Diagnostics.ProcessStartInfo]::new()
$buildInfo.FileName = (Get-Command cmake -CommandType Application -ErrorAction Stop).Source
$buildInfo.WorkingDirectory = Split-Path $PSScriptRoot -Parent
$buildInfo.UseShellExecute = $false
$buildInfo.CreateNoWindow = $true
$buildInfo.RedirectStandardOutput = $true
$buildInfo.RedirectStandardError = $true
foreach ($argument in @('--build', $BuildDirectory, '--config', $Configuration, '--target') + $Target + @('--parallel', "$Jobs")) {
    $buildInfo.ArgumentList.Add($argument)
}

# Some command hosts supply both Path and PATH. MSBuild's case-insensitive
# environment dictionary rejects that block when it starts CL.exe.
# Normalize only the child process; never rewrite Windows/user environment.
$inherited = [Environment]::GetEnvironmentVariables('Process')
$buildInfo.Environment.Clear()
foreach ($entry in $inherited.GetEnumerator()) {
    if ($entry.Key -ine 'PATH') {
        $buildInfo.Environment[$entry.Key.ToUpperInvariant()] = $entry.Value
    }
}

# Prefer the host's uppercase PATH (which can contain runtime tools), then
# retain any additional entries from the other spelling(s).
$pathKeys = @($inherited.Keys | Where-Object { $_ -ieq 'PATH' } | Sort-Object { if ($_ -ceq 'PATH') { 0 } else { 1 } })
$seenPaths = [System.Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
$pathParts = [System.Collections.Generic.List[string]]::new()
foreach ($key in $pathKeys) {
    foreach ($part in ($inherited[$key] -split ';')) {
        if ($seenPaths.Add($part)) { $pathParts.Add($part) }
    }
}
$buildInfo.Environment['PATH'] = $pathParts -join ';'
$buildInfo.Environment['MSBUILDDISABLENODEREUSE'] = '1'

$buildProcess = [System.Diagnostics.Process]::Start($buildInfo)
try {
    # Drain both streams concurrently to avoid a full pipe blocking the build.
    $stdout = $buildProcess.StandardOutput.BaseStream.CopyToAsync([Console]::OpenStandardOutput())
    $stderr = $buildProcess.StandardError.BaseStream.CopyToAsync([Console]::OpenStandardError())
    $buildProcess.WaitForExit()
    [System.Threading.Tasks.Task]::WaitAll([System.Threading.Tasks.Task[]]@($stdout, $stderr))
    $buildExitCode = $buildProcess.ExitCode
}
finally {
    $buildProcess.Dispose()
}
exit $buildExitCode
