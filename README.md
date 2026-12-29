<h1 align="center">Vectorverse</h1>
<p align="center"><strong>Two disks pass through each other. Energy and momentum still check out.</strong></p>

<p align="center">
  <a href="https://taz33m.github.io/vectorverse/"><strong>Run the collision lab ↗</strong></a> ·
  <a href="https://taz33m.github.io/vectorverse/?offset=0.22&amp;t=0.093040295">Inspect a glancing blow</a> ·
  <a href="#run-the-same-experiment-in-c">C++ recorder</a> ·
  <a href="docs/benchmark.md">Benchmark</a> ·
  <a href="#open-the-sandbox">Desktop app</a>
</p>

[![Two synchronized tracks at 133.33 ms. A has passed B in the discrete run and bounced off it in the continuous run. Both display 576 J.](docs/collision-lab.png)](https://taz33m.github.io/vectorverse/)

Two 1 kg disks start 4.8 m apart, each moving at 24 m/s toward the other. At 15 steps per second their centers swap sides between two samples. A solver that checks for overlap only at the end of each step misses the entire collision.

**The disks should touch at 91.67 ms.** Their radii add up to 0.4 m, so they have to close 4.4 m at 48 m/s. Both simulations report 576 J and zero total momentum throughout. The direction of disk A tells you which one got the collision right.

## Try it in the browser

1. [Open the lab](https://taz33m.github.io/vectorverse/) and press **Play**. Use the step buttons to see the last sample before impact and the first one after it.
2. Select **Hit at 91.67 ms** to jump to contact. Change the step rate, then try **Glancing blow** or **Near miss**.
3. Adjust mass, speed, vertical offset or restitution. **Share run** copies a link with the settings and time. **Export CSV** records both runs.

The browser uses the [C++ physics engine](src/PhysicsEngine.cpp) compiled to WebAssembly. JavaScript draws the paths between samples using the recorded contacts. To work offline, save the [self-contained lab](https://taz33m.github.io/vectorverse/vectorverse.html) as HTML and open it locally.

## Run the same experiment in C++

Use CMake 3.20+ and a C++17 compiler. This build runs without a window or SFML.

```sh
cmake -S . -B build -DVECTORVERSE_GUI=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure

./build/bin/trace impact discrete > build/discrete.csv
./build/bin/trace impact continuous > build/continuous.csv
./build/bin/trace impact continuous --speed 24 --hz 15 --offset 0.22 --mass 2 --restitution 0.8
```

At 133.33 ms, compare `x_m` and `vx_m_s` for each body in the two default runs.

| Detection | A position x | A velocity x | B position x | B velocity x |
| --- | ---: | ---: | ---: | ---: |
| Discrete | 5.6 m | +24 m/s | 4.0 m | −24 m/s |
| Continuous | 3.6 m | −24 m/s | 6.0 m | +24 m/s |

The impact recorder uses an unbounded plane centered vertically at y = 0, with positive y upward. Each step produces one row per disk, A = 1 and B = 2. The energy, x momentum, contact count and first contact time are repeated on both rows. A blank time means no impulse during that interval. See the [parameters and CSV guide](QUICK_REFERENCE.md#collision-lab).

## How far does it hold up?

| Independent check | Discrete | Continuous |
| --- | ---: | ---: |
| Missed impulses in 3,840 expected collisions | 1,764 | **0** |
| False impulses in 128 near misses | 0 | **0** |
| Incorrect endpoints in 128 multi-bounce wall paths | 128 | **0** |

The test constructs known impacts at different instants, speeds, angles, mass ratios and restitution values. It checks final positions and velocities independently of the solver. A late or misdirected impulse can still fail these checks even when a collision was recorded.

```sh
./build/bin/impact_benchmark
./build/bin/impact_trial --all
```

The second command checks **4,406,640 two-disk trials**, one per combination of the browser controls. The comparison covers force-free motion. Gravity, springs and drag still depend on the integrator and time step. Each step handles at most 64 impulses, and simultaneous contacts are resolved sequentially. The [benchmark notes](docs/benchmark.md) explain the tolerances, exclusions and behavior at the limit.

[Measured CSV](docs/impact-results.csv) · [Test cases](tests/contacts.cpp) · [Build and test the browser lab](BUILD_AND_RUN.md#browser-lab)

## Try a conservation experiment

A 1 kg mass starts 3 m from equilibrium on a 9 N/m spring. Its initial energy is **40.50 J**. What happens after five seconds without damping?

With the native build above, run the same five seconds using three different integration methods.

```sh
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

![SFML projectile experiment showing a trail, velocity arrow and energy history](experiment.png)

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

Press **D** to switch contact detection and restart. Click to add a ball. **Right-drag** one to preview the next 2.5 seconds, including collisions. Release to launch in the opposite direction. **Space** pauses, **S** advances a single step, and **R** restores the experiment. See the [control and formula sheet](QUICK_REFERENCE.md).

## Record a desktop scene

```sh
./build/bin/trace projectile verlet > build/flight.csv
./build/bin/trace collision semi > build/collision.csv
```

Choose `sandbox`, `projectile`, `collision` or `spring`, followed by `euler`, `semi` or `verlet`. Add an optional third argument, `continuous` (default) or `discrete`. With no arguments the recorder uses projectile motion and velocity Verlet. It writes 601 snapshots from 0 to 5 s, one row per body per snapshot. Coordinates use metres from the **bottom left** with positive y upward. The last three columns are **whole-system joules** repeated on each body row. Use one row per time when plotting energy.

## Scope

Circles collide with each other and axis-aligned walls. The model has no rotation. Velocity Verlet re-evaluates the spring force and holds drag constant within a step. Only the sandbox starts with drag. The spring has zero rest length. The trail follows the first body.

## License

This project is educational software. Feel free to use, modify, and distribute for educational purposes.
