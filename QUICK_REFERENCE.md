# Vectorverse lab sheet

| Input | Action |
|---|---|
| 1 / 2 / 3 / 4 | Sandbox / projectile / elastic collision / spring |
| Space / S | Pause or resume / advance 1⁄120 s while paused |
| I | Cycle the integrator and restart the scene |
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
