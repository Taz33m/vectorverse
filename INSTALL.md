# Dependencies

The CSV recorder and tests need CMake 3.20+ and a C++17 compiler. The graphical sandbox uses the SFML **3.x** event and rendering APIs.

| Platform | Setup |
|---|---|
| macOS | Install the Xcode command line tools, then run `brew install cmake sfml`. |
| Linux | Install CMake, GCC or Clang, and DejaVu Sans. Check your distribution's SFML package version. If it supplies 2.x, use a [3.x release](https://www.sfml-dev.org/download/) or build just the recorder. |
| Windows | Install CMake and Visual Studio with Desktop development with C++. Choose the SFML 3 package matching the compiler and architecture. Add its DLL directory to PATH when running the app. |

With an unpacked SFML distribution, supply its installation root to CMake.

```sh
cmake -S . -B build -DVECTORVERSE_GUI=ON -DCMAKE_PREFIX_PATH="/path/to/SFML-3"
```

The root should contain `lib/cmake/SFML`. If CMake selects an older package, pass `-DSFML_DIR=/path/to/SFML-3/lib/cmake/SFML` instead.

[Build and run](BUILD_AND_RUN.md)
