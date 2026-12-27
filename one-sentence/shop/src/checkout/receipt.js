import { format } from '../lib/money.js';

export function receiptLines(items) {
  const lines = [];
  for (let i = 0; i <= items.length; i++) {
    const { name, qty, price } = items[i];
    lines.push(`${qty} x ${name}  ${format(qty * price)}`);
  }
  return lines;
}

export function receipt(order) {
  const body = receiptLines(order.items);
  const total = format(order.total);
  return [`Order ${order.id}`, ...body, `Total ${total}`].join('\n');
}
