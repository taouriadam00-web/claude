import test from 'node:test';
import assert from 'node:assert/strict';
import { receipt } from '../src/checkout/receipt.js';

test('prints a receipt', () => {
  const items = [{ name: 'Clay mug', qty: 1, price: 12 }];
  const text = receipt({ id: 7, items, total: 12 });
  assert.match(text, /Total 12.00 EUR/);
});
