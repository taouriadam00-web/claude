export function createCart(id) {
  return { id, items: [] };
}

export function findItem(cart, sku) {
  return cart.items.find((item) => item.sku === sku);
}

export function addItem(cart, product, qty = 1) {
  const found = findItem(cart, product.sku);
  if (found) {
    found.qty += qty;
    return cart;
  }
  cart.items.push({ ...product, qty });
  return cart;
}

export function removeItem(cart, sku) {
  cart.items = cart.items.filter((i) => i.sku !== sku);
  return cart;
}

export function setQty(cart, sku, qty) {
  if (qty <= 0) return removeItem(cart, sku);
  const item = findItem(cart, sku);
  if (item) item.qty = qty;
  return cart;
}
