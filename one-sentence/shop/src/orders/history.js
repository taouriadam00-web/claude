import { round } from '../lib/money.js';

export function byCustomer(orders, customer) {
  return orders.filter((o) => o.customer === customer);
}

export function spent(orders) {
  return round(orders.reduce((sum, o) => sum + o.total, 0));
}

export function newestFirst(orders) {
  return [...orders].sort((a, b) => b.id - a.id);
}
