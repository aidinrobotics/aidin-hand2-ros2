// The values behind the Specification panel. They follow docs/ko/01_specification.md, so change
// both together. The speeds are also the limits the viewer moves the joints at.

export const JOINT_SPEED_DEG_PER_S = 140;
export const JOINT3_SPEED_DEG_PER_S = 200;

export const SPECIFICATION = [
  ['DOF', '21 DoF (active 16, passive 5)'],
  ['DOF (finger)', 'thumb 4 DoF, finger 3 DoF'],
  ['Fingertip force', '23 N'],
  ['Payload', '28 kg'],
  ['Joint speed', `${JOINT_SPEED_DEG_PER_S}°/s`],
  ['Backdrivability', 'TRUE'],
  ['Size', '220 × 95 × 75.5 mm'],
  ['Weight', '1.25 kg'],
  ['Tactile sensor', '143 EA (finger 85 EA, palm 58 EA)'],
  ['Tactile sampling rate', '100 Hz'],
  ['Communication', 'CAN FD'],
  ['Control rate', '500 Hz'],
  ['Joint state', 'position, velocity, effort (estimated)'],
  ['Actuator state', 'position, velocity, current'],
];
