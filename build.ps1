$ErrorActionPreference = 'Stop'

$source = Join-Path $PSScriptRoot 'src/main.c'
$windowSource = Join-Path $PSScriptRoot 'src/window.c'
$cameraSource = Join-Path $PSScriptRoot 'src/camera.c'
$renderer = Join-Path $PSScriptRoot 'src/renderer.c'
$geometryRenderer = Join-Path $PSScriptRoot 'src/geometry_renderer.c'
$hudRenderer = Join-Path $PSScriptRoot 'src/hud_renderer.c'
$scene = Join-Path $PSScriptRoot 'src/scene.c'
$testData = Join-Path $PSScriptRoot 'src/test_data.c'
$benchmarkSource = Join-Path $PSScriptRoot 'src/benchmark.c'
$sokolHeaders = Join-Path $PSScriptRoot 'third_party/sokol'
$stbHeaders = Join-Path $PSScriptRoot 'third_party/stb'
$sdlSource = Join-Path $PSScriptRoot 'third_party/sdl'
$sdlBuild = Join-Path $PSScriptRoot 'build/sdl3'
$sdlHeaders = Join-Path $sdlSource 'include'
$output = Join-Path $PSScriptRoot 'siskin.exe'

$timer = [System.Diagnostics.Stopwatch]::StartNew()
$envCheck = Join-Path $sdlSource 'CMakeLists.txt'
if (-not (Test-Path -LiteralPath $envCheck)) {
    throw 'SDL3 sources are missing. Run git submodule update --init first.'
}
if (-not (Test-Path -LiteralPath (Join-Path $sdlBuild 'CMakeCache.txt'))) {
    cmake -S $sdlSource -B $sdlBuild -G 'MinGW Makefiles' `
        -DCMAKE_BUILD_TYPE=Release -DSDL_SHARED=ON -DSDL_STATIC=OFF `
        -DSDL_TESTS=OFF -DSDL_TEST_LIBRARY=OFF -DSDL_EXAMPLES=OFF -DSDL_INSTALL=OFF `
        -DSDL_AUDIO=OFF -DSDL_CAMERA=OFF -DSDL_JOYSTICK=OFF -DSDL_HAPTIC=OFF `
        -DSDL_SENSOR=OFF -DSDL_RENDER=OFF -DSDL_GPU=OFF
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
cmake --build $sdlBuild --parallel ([Math]::Min(8, [Environment]::ProcessorCount))
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
$sdlDll = Join-Path $sdlBuild 'SDL3.dll'
$runtimeDll = Join-Path $PSScriptRoot 'SDL3.dll'
if (-not (Test-Path -LiteralPath $runtimeDll) -or
    (Get-FileHash -LiteralPath $sdlDll).Hash -ne (Get-FileHash -LiteralPath $runtimeDll).Hash) {
    Copy-Item -LiteralPath $sdlDll -Destination $runtimeDll
}

gcc -std=c17 -Wall -Wextra -mwin32 -isystem $sokolHeaders -isystem $sdlHeaders -isystem $stbHeaders `
    $source $windowSource $cameraSource $renderer $geometryRenderer $hudRenderer $scene $testData $benchmarkSource `
    -o $output -L $sdlBuild -lSDL3 -lkernel32 -luser32 -lshell32 -lgdi32 -lopengl32
$buildExitCode = $LASTEXITCODE
$timer.Stop()

Write-Host ('Build time: {0:0.000} s' -f $timer.Elapsed.TotalSeconds)
if ($buildExitCode -ne 0) {
    exit $buildExitCode
}
