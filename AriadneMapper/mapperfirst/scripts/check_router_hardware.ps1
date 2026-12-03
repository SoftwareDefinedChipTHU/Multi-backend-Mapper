param(
    [string]$HardwareRoot = '',
    [string]$MapperChecks = '',
    [string]$SbtLauncher = '',
    [string]$TestCommand = 'testOnly RouterV1.RouterMapperTemporalSuite -- -z topology1',
    [int]$TraceEvery = 512,
    [string]$LogName = 'hardware_array_checks.log'
)

$ErrorActionPreference = 'Stop'
$mapperWorkspace = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$artifacts = Join-Path $mapperWorkspace 'build/router_support'
if (-not $HardwareRoot) { $HardwareRoot = Join-Path $artifacts 'hardware' }
if (-not $MapperChecks) { $MapperChecks = Join-Path $artifacts 'production_checks' }
$HardwareRoot = (Resolve-Path -LiteralPath $HardwareRoot).Path
$MapperChecks = (Resolve-Path -LiteralPath $MapperChecks).Path
# Compile only the workspace hardware snapshot; preserve the original Ariadne.
if (-not $HardwareRoot.StartsWith($mapperWorkspace + [IO.Path]::DirectorySeparatorChar,
        [StringComparison]::OrdinalIgnoreCase)) {
    throw 'HardwareRoot must be a hardware copy inside the mapper workspace.'
}
if (-not $SbtLauncher) {
    $SbtLauncher = Join-Path $env:LOCALAPPDATA 'Coursier/cache/arc/https/github.com/sbt/sbt/releases/download/v1.10.1/sbt-1.10.1.zip/sbt/bin/sbt-launch.jar'
}
$SbtLauncher = (Resolve-Path -LiteralPath $SbtLauncher).Path
if ([IO.Path]::GetFileName($LogName) -ne $LogName) { throw 'LogName must be a filename.' }
$logPath = Join-Path $artifacts $LogName
$testDirectory = Join-Path $HardwareRoot 'router/test'
& python (Join-Path $PSScriptRoot 'prepare_router_temporal_tests.py') --hardware $HardwareRoot
if ($LASTEXITCODE -ne 0) { throw 'Preparing temporal test adapters failed.' }
Copy-Item -Path (Join-Path $mapperWorkspace 'tests/router_hardware/*.scala') -Destination $testDirectory -Force
$env:TEMPORAL_ARRAY_SYSTEM = 'cursor'
$env:TEMPORAL_ARRAY_CARRY = 'off'
$env:MAPPER_ROUTER_TRACE_EVERY = [string]$TraceEvery
$env:MAPPER_ROUTER_CHECKS = $MapperChecks.Replace('\','/')
$env:CPLUS_INCLUDE_PATH = (Join-Path $HardwareRoot 'windows-icarus/include').Replace('\','/')
$javaArgs = @('-Xmx8G','-Xss8M','-XX:+UseG1GC',
    ('-Duser.home=' + $env:USERPROFILE.Replace('\','/')),
    ('-Dsbt.boot.directory=' + (Join-Path $artifacts 'sbt-boot').Replace('\','/')),
    ('-Dsbt.global.base=' + (Join-Path $artifacts 'sbt-global').Replace('\','/')),
    ('-Dsbt.ivy.home=' + (Join-Path $artifacts 'ivy').Replace('\','/')),
    '-jar',$SbtLauncher,$TestCommand)
Push-Location -LiteralPath $HardwareRoot
try {
    Write-Host "Running router RTL checks; log: $logPath"
    & java @javaArgs *> $logPath
    $testExitCode = $LASTEXITCODE
} finally { Pop-Location }
Get-Content -LiteralPath $logPath -Tail 25
exit $testExitCode
