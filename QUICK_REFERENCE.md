# Vectorverse lab sheet

| Input | Action |
|---|---|
| 1 / 2 / 3 / 4 | Sandbox / projectile / elastic collision / spring |
| Space / S | Pause or resume / advance 1⁄120 s while paused |
| I | Cycle the integrator and restart the scene |
| D | Switch between continuous and discrete contacts and restart the scene |
| R / C | Reset this scene / clear all bodies and history |
| G | Switch gravity on or off |
| V / F | Toggle blue velocity arrows / orange force arrows from the last step |
| Left click | Add a 1 kg ball |
| Right-drag a ball | Freeze time and aim. Release to launch, or press Escape to cancel. |

A one-metre pull gives 3 m/s of launch speed. The preview advances a copy of the world. Each dot on the preview represents 0.05 s, while the mint trail marks past positions every 0.10 s.

## Three checks

1. **Projectile** starts 0.6 m above the floor with velocity (3.6, 9.8) m/s. With velocity Verlet, at 1 s its vertical velocity is zero and its height is 5.5 m. The ball still carries 6.48 J of horizontal kinetic energy.
2. **Elastic collision** starts with momenta of +2 and −2 kg m/s. Compare the signs in the CSV before and after 1.44 s. Momentum of the two-body system changes if either ball strikes a wall.
3. **Spring** has period 2π√(m/k), about 2.09 s. Compare its energy at maximum stretch (½kx²) with its energy at the anchor (½mv²).

The grid has 100 pixels per metre. Gravity is 9.8 m/s² downward, and gravitational potential uses height above the floor. Adding a body, relaunching one or toggling gravity changes the energy budget.

## Collision lab

[Open in the browser](https://taz33m.github.io/vectorverse/). The browser and `trace impact` use the same unbounded two-disk trial. Both disks have radius 0.2 m. A has mass 1 kg. Their initial x coordinates are 2.4 and 7.2 m and their initial y coordinates are +offset/2 and −offset/2. Only normal impulses change velocity.

| CLI input | Default | Allowed range |
| --- | ---: | --- |
| `--speed` | 24 | 6–48 m/s per disk, initially opposite |
| `--hz` | 15 | 15, 30, 60, 120 or 240 steps/s |
| `--mass` | 1 | 0.25–4 kg for B |
| `--restitution` | 1 | 0–1, the fraction of relative normal speed retained after impact |
| `--offset` | 0 | 0–0.6 m vertical separation. At 0.4 m the disks are tangent and exchange no impulse. |

The trial ends at the first full step at or after 4.8 / speed seconds. When changing the step rate, compare at matching times. Select the highlighted impact time to see the exact frame between samples.

`time_s` measures elapsed seconds from launch. `body` is 1 or 2. Positions and velocities use metres and seconds. The remaining columns describe the whole system and repeat for both disks. Use a single row per mode and time when summing contacts or plotting energy.

- `kinetic_J`, `potential_J` and `total_J` give joules. Potential is zero in this trial.
- `mode` is `discrete` or `continuous`. The browser exports both runs. The recorder writes the requested one, defaulting to continuous.
- `momentum_x_kg_m_s` is signed x momentum.
- `contacts` counts impulses since the prior sample. `first_contact_s` gives the first one's absolute time in seconds, blank for none.

The desktop elastic scene and `trace collision` are a different, slower experiment with unequal masses, walls and a five-second duration.
