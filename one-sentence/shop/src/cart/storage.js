const KEY = 'shop.cart';

export function saveCart(store, cart) {
  store.setItem(KEY, JSON.stringify(cart));
}

export function loadCart(store) {
  const raw = store.getItem(KEY);
  if (!raw) return null;
  try {
    return JSON.parse(raw);
  } catch {
    store.removeItem(KEY);
    return null;
  }
}
