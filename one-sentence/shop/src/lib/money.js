export function round(value) {
  return Math.round((value + Number.EPSILON) * 100) / 100;
}

export function format(value, currency = 'EUR') {
  return `${round(value).toFixed(2)} ${currency}`;
}

export function parse(text) {
  const value = Number(text.replace(/[^0-9.-]/g, ''));
  if (Number.isNaN(value)) {
    throw new Error(`not an amount: ${text}`);
  }
  return value;
}
