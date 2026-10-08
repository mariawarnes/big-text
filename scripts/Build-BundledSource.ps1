$ErrorActionPreference = 'Stop'
# Run from the extracted corresponding-source archive in a VS developer shell.
& cmake -S $PSScriptRoot -B "$PSScriptRoot/build" -A x64 `
    "-DFETCHCONTENT_SOURCE_DIR_COMMONLIBSSE=$PSScriptRoot/vendor/CommonLibSSE-NG" `
    "-DFETCHCONTENT_SOURCE_DIR_DIRECTXTK=$PSScriptRoot/vendor/DirectXTK" `
    "-DFETCHCONTENT_SOURCE_DIR_SPDLOG=$PSScriptRoot/vendor/spdlog" `
    "-DFETCHCONTENT_SOURCE_DIR_RAPIDCSV=$PSScriptRoot/vendor/rapidcsv"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& cmake --build "$PSScriptRoot/build" --config Release --parallel 4
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& ctest --test-dir "$PSScriptRoot/build" -C Release --output-on-failure
exit $LASTEXITCODE
