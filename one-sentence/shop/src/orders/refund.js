import { round } from '../lib/money.js';

export function refundable(order) {
  const refunded = order.refunded ?? 0;
  return round(order.total - refunded);
}

export function refund(order, amount) {
  if (amount > refundable(order)) {
    throw new Error('refund is larger than the order');
  }
  const refunded = round((order.refunded ?? 0) + amount);
  return { ...order, refunded };
}
