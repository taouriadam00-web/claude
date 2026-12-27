import test from 'node:test';
import assert from 'node:assert/strict';
import { cartTotal, amountDue } from '../src/checkout/total.js';
import { checkout } from '../src/checkout/checkout.js';
import { percent, fixed, bestOf } from '../src/checkout/discount.js';
import { addTax, rateFor } from '../src/checkout/tax.js';
import { shippingCost } from '../src/checkout/shipping.js';

const items = [
  { sku: 'tea', name: 'Green tea', price: 4.5, qty: 2 },
  { sku: 'mug', name: 'Clay mug', price: 12, qty: 1 },
];
const deps = (ok = true) => ({
  stock: new Map([['tea', 5], ['mug', 1]]),
  gateway: { charge: async () => ({ ok, id: 'p1', reason: 'card' }) },
});

test('totals a cart', () => {
  assert.equal(cartTotal(items), 21);
});
test('empty cart is zero', () => {
  assert.equal(cartTotal([]), 0);
});
test('applies a discount', () => {
  assert.equal(amountDue({ items }, percent(10)), 18.9);
});
test('never goes below zero', () => {
  assert.equal(amountDue({ items }, () => 99), 0);
});
test('picks the best discount', () => {
  assert.equal(bestOf(percent(10), fixed(5))(21), 5);
});
test('checkout creates an order', async () => {
  const order = await checkout({ items }, 'card', deps());
  assert.equal(order.total, 21);
});
test('declined card frees stock', async () => {
  const d = deps(false);
  await assert.rejects(checkout({ items }, 'card', d), /declined/);
  assert.equal(d.stock.get('mug'), 1);
});
test('adds tax', () => {
  assert.equal(addTax(10, 'FR'), 12);
});
test('unknown country throws', () => {
  assert.throws(() => rateFor('XX'));
});
test('ships free over fifty', () => {
  assert.equal(shippingCost(items, 60), 0);
});
