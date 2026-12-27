import test from 'node:test';
import assert from 'node:assert/strict';
import { reserve, release } from '../src/catalog/stock.js';
import { search } from '../src/catalog/search.js';
import { createProduct, onSale } from '../src/catalog/product.js';
import { openSession, touch } from '../src/users/session.js';
import { missingFields, label } from '../src/users/address.js';

test('reserves stock', () => {
  const stock = new Map([['tea', 3]]);
  reserve(stock, [{ sku: 'tea', qty: 2 }]);
  assert.equal(stock.get('tea'), 1);
});
test('releases stock', () => {
  const stock = new Map([['tea', 1]]);
  release(stock, [{ sku: 'tea', qty: 2 }]);
  assert.equal(stock.get('tea'), 3);
});
test('refuses when sold out', () => {
  assert.throws(() => reserve(new Map(), [{ sku: 'tea', qty: 1 }]));
});
test('finds by name', () => {
  const found = search([{ name: 'Clay mug' }, { name: 'Tea' }], 'mug');
  assert.equal(found.length, 1);
});
test('product needs a sku', () => {
  assert.throws(() => createProduct({ price: 1 }));
});
test('marks a sale price', () => {
  assert.equal(onSale({ price: 10 }, 50).price, 5);
});
test('session expires', () => {
  assert.equal(touch(openSession({ id: 1 }, 0), 1e9), null);
});
test('spots missing address', () => {
  assert.deepEqual(missingFields({ name: 'A' }).length, 4);
});
test('prints an address', () => {
  const a = { name: 'A', street: 'B', zip: '1', city: 'C', country: 'FR' };
  assert.equal(label(a), 'A\nB\n1 C\nFR');
});
