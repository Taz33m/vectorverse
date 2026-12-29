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

## Reproduce the desktop image

```sh
./build/bin/vectorverse --snapshot build/flight.png
```

This renders the projectile after exactly 210 steps using SFML's offscreen render texture. It needs a working graphics context. If text is missing, check for Helvetica on macOS, DejaVu Sans on Linux or Arial on Windows.

## Browser lab

Activate [Emscripten](https://emscripten.org/docs/getting_started/downloads.html) 4.0.15 and use Python 3.10+ with Bash. From the repository root, build and serve the lab.

```sh
bash web/build.sh
python3 -m http.server 4594 --bind 127.0.0.1 --directory build/site
```

Open [localhost:4594](http://127.0.0.1:4594/). For a portable copy, open `build/site/vectorverse.html` directly. The other entry point, `index.html`, imports JavaScript modules and needs an HTTP server. The build compiles the same C++ sources used by the native recorder and embeds the WebAssembly in a module.

With the local server running and the native recorder in `build/bin`, run the browser checks from another terminal.

```sh
python3 -m pip install playwright
python3 -m playwright install chromium --only-shell
python3 tests/check_lab.py
```

The check compares the CSV from all six scenarios and a custom run with the native executable. It also reopens a shared link and exercises the portable copy offline. Use `--trace path/to/trace` for another build directory. The [GitHub workflow](.github/workflows/checks.yml) publishes only the checked site.
