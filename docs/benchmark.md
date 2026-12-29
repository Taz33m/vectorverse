# When conservation misses a collision

The [lab](https://taz33m.github.io/vectorverse/) starts with equal and opposite velocities. Continuing through the other disk and exchanging velocities both preserve total kinetic energy and momentum. Only one path respects the contact constraint. We check the change in **each** body's velocity and where it ends up.

## One-step benchmark

Run the [native build](../README.md#run-the-same-experiment-in-c) and save `build/bin/impact_benchmark` output as CSV. The [reference results](impact-results.csv) use Apple Clang 21.0.0 on arm64, Release mode. The test returns a failure if continuous mode misses an expected impulse, produces a false one, leaves a closing pair, records the wrong contact count or exceeds the state tolerances. The discrete solver is retained as a control.

[The generator](../tests/impact_benchmark.cpp) builds collisions backwards from known contact positions. This avoids using the engine's time-of-impact routine to compute expected answers. At 120 steps/s there are 16 impact times at odd multiples of 1/32 of a step. Relative travel doubles from 4 to 512 pixels per step. There are 100 pixels per metre.

| Family | Cases per mode | Construction |
| --- | ---: | --- |
| Head-on | 1,152 | Centers separated by (40, 0) pixels at impact |
| Oblique | 1,152 | Separation (24, 32), radius sum 40 |
| Grazing | 1,152 | Separation (11, 60), radius sum 61 |
| Static target | 384 | Oblique impact with fixed B |
| Near miss | 128 | Closest distance exceeds radius sum by 1/64 pixel |
| Walls | 128 | 3, 5, 7 or 9 reflections, counted per wall face |

For moving pairs, mass A is 1 kg and mass B is 0.25, 1 or 4 kg. Restitution takes values 0, 0.5 and 1. For each hit, the reference applies a normal impulse at the specified time and advances both bodies for the remaining fraction of the step. For walls the reference unfolds the rectangle, traces a straight line and folds it back using reflection parity.

A missed impulse leaves relative velocity unchanged to within 0.05 px/s. A pair still closing along the known contact normal after the step also signals failure. These categories overlap. A wrong final state means either body's Euclidean position error exceeds 0.001 px or velocity error exceeds 0.05 px/s.

| Measure | Discrete | Continuous |
| --- | ---: | ---: |
| Missed impulses / 3,840 | 1,764 | 0 |
| Still closing / 3,840 | 2,456 | 0 |
| Incorrect final state / 4,096 | 3,719 | 0 |
| Largest position error | 793.60004 px | 0.000085 px |
| Largest velocity error | 98,304 px/s | 0.002621 px/s |

The discrete failure rate depends on this deliberately difficult distribution of speeds and impact times. It does not estimate how often a typical sandbox session will miss a collision.

## Every setting in the lab

`build/bin/impact_trial --all` runs the continuous solver over 43 speeds × 5 step rates × 16 masses × 21 restitution values × 61 vertical offsets. Each of the 4,406,640 runs starts from the same horizontal separation and ends after a full crossing interval rounded up to the next step.

[The independent calculation](../tests/impact_trial.cpp) uses the horizontal leg of the right triangle at contact. For offsets below 0.4 m this gives the distance the centers must close, hence the expected impact time and normal. At or above 0.4 m the expected impulse count is zero.

The checks allow 10 µs in impact time, 0.00001 m in center separation at contact, 0.0002 m per final position component, 0.001 m/s per final velocity component and 0.00005 kg·m/s in x momentum at every sample. This sweep covers the browser's parameter grid in native C++. The separate [browser test](../tests/check_lab.py) compares actual downloads for six presets and one custom run against the recorder.

## Solver limits

The [engine](../src/PhysicsEngine.cpp) resolves the earliest approaching circle or wall hit, advances every body to that instant and repeats for the rest of the linear motion within the step. The contacts in `getContacts()` use seconds from the start of that update. The recorder converts those times to seconds from launch. End-of-step discrete checks assign any impulse to the sample time.

- The swept path is straight between impacts. The tests above use zero external forces. Accuracy under gravity, drag and springs still depends on the integration method and step size.
- The solver scans all circle pairs again after every impulse. It resolves tied contacts sequentially. Several bodies arriving together can give order-dependent results. Stacked bodies and persistent contact require further evaluation.
- If another collision is needed after 64 impulses in one step, the continuous solver stops moving at the last resolved impact and sets `eventLimitReached`. The sandbox pauses and the recorder reports an error.
- Float precision limits near-tangent cases. A roundoff guard suppresses tiny residual inward speeds after inelastic impact. The [contact regressions](../tests/contacts.cpp) include a glancing case that once repeated until the event cap, an exact tangency, a corner and an initial overlap.
