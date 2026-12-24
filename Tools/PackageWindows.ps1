param(
    [string]$EngineRoot = $env:UE_ROOT,
    [string]$Configuration = "Shipping",
    [string]$ArchiveDirectory = (Join-Path $PSScriptRoot "..\\Build\\Windows")
)
$ErrorActionPreference = "Stop"
$ProjectRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$ProjectFile = Join-Path $ProjectRoot "NovosibirskOpenWorld.uproject"
if (-not (Test-Path $ProjectFile)) { throw "Project file not found: $ProjectFile" }
if ([string]::IsNullOrWhiteSpace($EngineRoot)) {
    $candidates = @(
        "C:\\Program Files\\Epic Games\\UE_5.6",
        "D:\\Program Files\\Epic Games\\UE_5.6",
        "C:\\Epic Games\\UE_5.6"
    )
    $EngineRoot = $candidates | Where-Object { Test-Path (Join-Path $_ "Engine\\Build\\BatchFiles\\RunUAT.bat") } | Select-Object -First 1
}
if ([string]::IsNullOrWhiteSpace($EngineRoot)) {
    throw "Unreal Engine 5.6 not found. Set UE_ROOT to its installation directory."
}
$EngineRoot = (Resolve-Path $EngineRoot).Path
$RunUAT = Join-Path $EngineRoot "Engine\\Build\\BatchFiles\\RunUAT.bat"
if (-not (Test-Path $RunUAT)) { throw "RunUAT.bat not found under $EngineRoot" }
$ArchiveDirectory = [System.IO.Path]::GetFullPath($ArchiveDirectory)
New-Item -ItemType Directory -Force -Path $ArchiveDirectory | Out-Null
& $RunUAT BuildCookRun "-project=$ProjectFile" -noP4 -platform=Win64 "-clientconfig=$Configuration" -build -cook -stage -pak -archive "-archivedirectory=$ArchiveDirectory" -utf8output
if ($LASTEXITCODE -ne 0) { throw "Unreal BuildCookRun failed with exit code $LASTEXITCODE" }
Write-Host "Windows package created at: $ArchiveDirectory"
