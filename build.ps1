# Compila MiniChain con la toolchain UCRT64 de MSYS2 y corre los tests.
$ErrorActionPreference = "Stop"
$env:PATH = "C:\msys64\ucrt64\bin;$env:PATH"

cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
cmake --build build
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
ctest --test-dir build --output-on-failure
exit $LASTEXITCODE
