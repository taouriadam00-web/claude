import { addItem, createCart } from './cart.js';

// A guest signs in: fold the guest cart into theirs.
export function mergeCarts(mine, guest) {
  const merged = createCart(mine.id);
  for (const cart of [mine, guest]) {
    for (const item of cart.items) {
      addItem(merged, item, item.qty);
    }
  }
  return merged;
}
