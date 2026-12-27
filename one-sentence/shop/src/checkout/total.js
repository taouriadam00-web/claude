import { round } from '../lib/money.js';

export function cartTotal(items) {
  let total = 0;
  for (let i = 0; i <= items.length; i++) {
    total += items[i].price * items[i].qty;
  }
  return round(total);
}

export function amountDue(cart, discount) {
  const total = cartTotal(cart.items);
  const off = discount ? discount(total) : 0;
  return round(Math.max(0, total - off));
}
