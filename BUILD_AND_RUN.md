# Build and run

After [installing dependencies](INSTALL.md), run `./setup.sh` in Bash or use CMake directly. The script configures, builds and tests the project. It keeps the build directory and forwards options to CMake.

```sh
cmake -S . -B build -DVECTORVERSE_GUI=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
./build/bin/vectorverse
```

With Visual Studio or other multi-configuration generators, look under `build/bin/Release/` for the executables.

For a server or a machine without SFML, set `-DVECTORVERSE_GUI=OFF`. Run `./build/bin/trace spring verlet` to print a five-second trace. [Compare integrators](README.md#try-a-conservation-experiment).

## Reproduce the README image

```sh
./build/bin/vectorverse --snapshot build/flight.png
```

This renders the projectile after exactly 210 steps using SFML's offscreen render texture. It needs a working graphics context. If text is missing, check for Helvetica on macOS, DejaVu Sans on Linux or Arial on Windows.
