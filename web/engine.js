import createPhysics from './physics.mjs';

const engine = await createPhysics();
export const simulate = engine.simulate;
