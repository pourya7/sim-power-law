# Build script for Windows using vcpkg (scoop installation)

# Find vcpkg from scoop installation
$vcpkgPath = $null

# Check common scoop app locations first (actual installation, not shims)
$scoopBase = if ($env:SCOOP) { $env:SCOOP } else { "$env:USERPROFILE\scoop" }
$scoopPaths = @(
    "$scoopBase\apps\vcpkg\current",
    "C:\Users\$env:USERNAME\scoop\apps\vcpkg\current"
)

foreach ($path in $scoopPaths) {
    if (Test-Path "$path\vcpkg.exe") {
        $vcpkgPath = $path
        Write-Host "Found vcpkg at: $vcpkgPath" -ForegroundColor Green
        break
    }
}

# If still not found, try to resolve from shim
if (-not $vcpkgPath) {
    $vcpkgCmd = Get-Command vcpkg -ErrorAction SilentlyContinue
    if ($vcpkgCmd) {
        # Read the shim to find actual path
        $shimContent = Get-Content "$scoopBase\shims\vcpkg.shim" -ErrorAction SilentlyContinue
        if ($shimContent) {
            $pathLine = $shimContent | Where-Object { $_ -match "^path\s*=" }
            if ($pathLine -match "path\s*=\s*(.+)") {
                $vcpkgPath = Split-Path -Parent $matches[1].Trim('"')
                Write-Host "Found vcpkg at: $vcpkgPath" -ForegroundColor Green
            }
        }
    }
}

if (-not $vcpkgPath) {
    Write-Host "vcpkg not found!" -ForegroundColor Red
    Write-Host "Please ensure vcpkg is installed via scoop: scoop install vcpkg" -ForegroundColor Yellow
    exit 1
}

$vcpkgToolchain = "$vcpkgPath\scripts\buildsystems\vcpkg.cmake"
if (-not (Test-Path $vcpkgToolchain)) {
    Write-Host "vcpkg toolchain not found at: $vcpkgToolchain" -ForegroundColor Red
    exit 1
}

# Create build directory
if (Test-Path "build") {
    Remove-Item -Recurse -Force "build"
}
New-Item -ItemType Directory -Path "build" | Out-Null

# Navigate to build directory
Set-Location "build"

# Configure with CMake (using MinGW Makefiles for scoop mingw)
Write-Host "Configuring project..." -ForegroundColor Cyan

# Set triplet for MinGW
$env:VCPKG_DEFAULT_TRIPLET = "x64-mingw-dynamic"
$env:VCPKG_DEFAULT_HOST_TRIPLET = "x64-mingw-dynamic"

# Find MinGW make (mingw32-make)
$mingwMake = Get-Command mingw32-make -ErrorAction SilentlyContinue
if (-not $mingwMake) {
    Write-Host "mingw32-make not found in PATH. Please ensure MinGW is installed via scoop." -ForegroundColor Red
    Set-Location ..
    exit 1
}

cmake .. -G "MinGW Makefiles" `
    -DCMAKE_TOOLCHAIN_FILE="$vcpkgToolchain" `
    -DVCPKG_TARGET_TRIPLET="x64-mingw-dynamic" `
    -DVCPKG_HOST_TRIPLET="x64-mingw-dynamic" `
    -DCMAKE_MAKE_PROGRAM="$($mingwMake.Source)" `
    -DCMAKE_BUILD_TYPE=Release

if ($LASTEXITCODE -ne 0) {
    Write-Host "CMake configuration failed!" -ForegroundColor Red
    Set-Location ..
    exit 1
}

# Build
Write-Host "Building project..." -ForegroundColor Cyan
cmake --build .

if ($LASTEXITCODE -ne 0) {
    Write-Host "Build failed!" -ForegroundColor Red
    Set-Location ..
    exit 1
}

# Copy required DLLs to build directory
Write-Host "Copying DLLs..." -ForegroundColor Cyan
$dllSource = ".\vcpkg_installed\x64-mingw-dynamic\bin"
if (Test-Path $dllSource) {
    Copy-Item "$dllSource\*.dll" -Destination "." -Force
    Write-Host "DLLs copied successfully" -ForegroundColor Green
} else {
    Write-Host "Warning: DLL source directory not found at $dllSource" -ForegroundColor Yellow
}

Write-Host "Build successful!" -ForegroundColor Green
Write-Host "Run the simulation with: .\build\sandpile_sim.exe" -ForegroundColor Green

# Return to root directory
Set-Location ..
