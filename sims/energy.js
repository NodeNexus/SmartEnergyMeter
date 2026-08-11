// SmartEnergyMeter.ino: real power, and currents under 0.15 A count as nothing.
const NOISE_AMPS = 0.15;
// Real power in watts and power factor at 230 V.
const LOADS = { kettle: [1500, 1], fridge: [140, 0.68], fan: [70, 0.86], lamp: [9, 0.6] };

export default {
  speed: 300,
  longestStep: 1000,
  note: 'Time runs 300 times faster here, so the energy total moves. Try the lamp on its own: it draws less than the sensor can tell from noise.',
  controls: [
    { type: 'switch', id: 'kettle', label: 'Kettle, 1500 W', value: false },
    { type: 'switch', id: 'fridge', label: 'Fridge, 140 W', value: true },
    { type: 'switch', id: 'fan', label: 'Fan, 70 W', value: true },
    { type: 'switch', id: 'lamp', label: 'LED lamp, 9 W', value: false },
    { type: 'range', id: 'mains', label: 'Mains voltage', min: 180, max: 260, value: 230, unit: 'V' },
  ],
  create: () => ({ voltage: NaN, current: NaN, power: NaN, powerFactor: NaN, energy: 1.284, nextMeasure: 0 }),
  step(s, c, dt, now) {
    if (now < s.nextMeasure) return;
    s.nextMeasure = now + 1000;
    s.voltage = c.mains + Math.sin(now / 47000) * 1.5;
    let real = 0, reactive = 0;
    for (const [name, [watts, factor]] of Object.entries(LOADS)) {
      if (!c[name]) continue;
      const power = watts * (s.voltage / 230) ** 2;
      real += power;
      reactive += power * Math.tan(Math.acos(factor));
    }
    const apparent = Math.hypot(real, reactive);
    s.current = apparent / s.voltage;
    s.power = real;
    if (s.current < NOISE_AMPS) s.current = s.power = 0;
    s.powerFactor = s.voltage * s.current > 1 ? Math.min(1, s.power / (s.voltage * s.current)) : NaN;
    s.energy += s.power / 3600 / 1000;
  },
  get: {
    '/api/state': (s) => ({ voltage: s.voltage, current: s.current, power: s.power, powerFactor: s.powerFactor, energy: s.energy }),
  },
  post: { '/api/reset': (s) => { s.energy = 0; return 'Energy total reset.'; } },
};
