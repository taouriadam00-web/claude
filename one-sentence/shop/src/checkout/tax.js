import { round } from '../lib/money.js';

const RATES = { FR: 0.2, DE: 0.19, ES: 0.21, IE: 0.23 };

export function rateFor(country) {
  const rate = RATES[country];
  if (rate === undefined) {
    throw new Error(`no tax rate for ${country}`);
  }
  return rate;
}

export function addTax(amount, country) {
  return round(amount * (1 + rateFor(country)));
}
