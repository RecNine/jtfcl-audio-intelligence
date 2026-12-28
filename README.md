# JTFCL Audio Intelligence
Desktop-Anwendung für Mastering und Restoration (macOS ARM64/Intel, Windows x64, Linux x86_64). Stand: Grundgerüst.

## Build
    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release --parallel
    ctest --test-dir build -C Release

Ohne GUI: `-DJTFCL_BUILD_APP=OFF`. Linux-Pakete: siehe `.github/workflows/build.yml`.
