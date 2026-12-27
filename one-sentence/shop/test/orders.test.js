import test from 'node:test';
import assert from 'node:assert/strict';
import { createOrder, advance, canCancel } from '../src/orders/order.js';
import { refund, refundable } from '../src/orders/refund.js';
import { spent, newestFirst } from '../src/orders/history.js';

const order = createOrder({ items: [] }, { id: 'p1' }, 30);

test('order starts paid', () => {
  assert.equal(order.status, 'paid');
});
test('order moves forward', () => {
  assert.equal(advance(order).status, 'packed');
});
test('cancel before shipping', () => {
  assert.equal(canCancel(order), true);
});
test('partial refund', () => {
  assert.equal(refundable(refund(order, 10)), 20);
});
test('refund has a limit', () => {
  assert.throws(() => refund(order, 31));
});
test('sums past orders', () => {
  assert.equal(spent([order, order]), 60);
});
test('newest order first', () => {
  assert.equal(newestFirst([{ id: 1 }, { id: 2 }])[0].id, 2);
});
