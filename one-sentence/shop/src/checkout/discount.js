import { round } from '../lib/money.js';

export const percent = (value) => (total) =>
  round(total * (value / 100));

export const fixed = (value) => (total) =>
  Math.min(value, total);

export function bestOf(...rules) {
  return (total) => {
    let best = 0;
    for (const rule of rules) {
      best = Math.max(best, rule(total));
    }
    return best;
  };
}
