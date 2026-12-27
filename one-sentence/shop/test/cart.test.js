import test from 'node:test';
import assert from 'node:assert/strict';
import { createCart, addItem, removeItem, setQty } from '../src/cart/cart.js';
import { mergeCarts } from '../src/cart/merge.js';
import { saveCart, loadCart } from '../src/cart/storage.js';

const tea = { sku: 'tea', name: 'Green tea', price: 4.5 };
const mug = { sku: 'mug', name: 'Clay mug', price: 12 };

test('adds an item', () => {
  assert.equal(addItem(createCart(1), tea).items.length, 1);
});
test('stacks the same item', () => {
  const cart = addItem(addItem(createCart(1), tea), tea, 2);
  assert.equal(cart.items[0].qty, 3);
});
test('removes an item', () => {
  const cart = addItem(createCart(1), tea);
  assert.deepEqual(removeItem(cart, 'tea').items, []);
});
test('zero quantity removes', () => {
  const cart = addItem(createCart(1), tea);
  assert.equal(setQty(cart, 'tea', 0).items.length, 0);
});
test('merges guest cart', () => {
  const mine = addItem(createCart(1), tea);
  const guest = addItem(addItem(createCart(2), tea), mug);
  assert.equal(mergeCarts(mine, guest).items.length, 2);
});
test('survives a reload', () => {
  const map = new Map();
  const store = {
    setItem: (k, v) => map.set(k, v),
    getItem: (k) => map.get(k),
  };
  saveCart(store, addItem(createCart(7), mug));
  assert.equal(loadCart(store).items[0].sku, 'mug');
});
