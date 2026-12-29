# Vectorverse

Launch a projectile, collide two masses, or watch a spring exchange kinetic and potential energy. The desktop sandbox and CSV recorder share the same C++17 simulation, so you can check the motion you see against a calculation.

![Projectile at 1.75 s, with a trail spaced every tenth of a second and total energy of 60.38 joules](experiment.png)

## Try a conservation experiment

A 1 kg mass starts 3 m from equilibrium on a 9 N/m spring. Its initial energy is **40.50 J**. What happens after five seconds without damping?

You only need CMake 3.20+ and a C++17 compiler to repeat the experiment.

```sh
cmake -S . -B build -DVECTORVERSE_GUI=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
for method in euler semi verlet; do
  ./build/bin/trace spring "$method" > "build/$method.csv"
  tail -1 "build/$method.csv"
done
```

| Integrator | Total energy at 5 s | Change from start |
|---|---:|---:|
| Forward Euler | 58.920 J | +18.420 J |
| Semi-implicit Euler | 41.006 J | +0.506 J |
| Velocity Verlet | 40.497 J | −0.003 J |

Measured at 120 steps per second on macOS with Apple Clang. The growing energy in forward Euler is a numerical artifact. In the app, press **4** to watch the spring, then **I** to restart it with a different integrator.

## Open the sandbox

The desktop target requires [SFML 3](https://www.sfml-dev.org/) with graphics support. On macOS, install dependencies with `brew install cmake sfml`. See the [installation notes](INSTALL.md) and [build guide](BUILD_AND_RUN.md) for other platforms.

```sh
./setup.sh
./build/bin/vectorverse
```

| Key | Experiment | What to look for |
|---|---|---|
| **1** | Sandbox | Different masses slow under linear damping and quadratic drag. |
| **2** | Projectile | The dots are closest at the apex. Horizontal speed stays constant before the first impact. |
| **3** | Elastic collision | The 1 kg and 2 kg masses reverse direction with zero net momentum and 3 J total energy. |
| **4** | Spring | Speed peaks as the mass crosses its anchor. |

Click to add a ball. **Right-drag** one to preview the next 2.5 seconds, including collisions. Release to launch in the opposite direction. **Space** pauses, **S** advances a single step, and **R** restores the experiment. See the [control and formula sheet](QUICK_REFERENCE.md).

## Record a run

```sh
./build/bin/trace projectile verlet > build/flight.csv
./build/bin/trace collision semi > build/collision.csv
```

Choose `sandbox`, `projectile`, `collision` or `spring`, followed by `euler`, `semi` or `verlet`. With no arguments the recorder uses projectile motion and velocity Verlet. It writes 601 snapshots from 0 to 5 s, one row per body per snapshot. Coordinates use metres from the **bottom left** with positive y upward. The last three columns are **whole-system joules** repeated on each body row. Use one row per time when plotting energy.

## Scope

Circle contacts use discrete overlap correction and normal impulses. Very fast objects can pass through each other between steps. Velocity Verlet re-evaluates the spring force and holds drag constant within a step. Only the sandbox starts with drag. The spring is an ideal zero-rest-length spring. The trail follows the first body.

## License

This project is educational software. Feel free to use, modify, and distribute for educational purposes.
