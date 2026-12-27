export function createProduct({ sku, name, price, weight }) {
  if (!sku) throw new Error('product needs a sku');
  if (price < 0) throw new Error('price below zero');
  return Object.freeze({ sku, name, price, weight });
}

export function onSale(product, percent) {
  const price = product.price * (1 - percent / 100);
  return { ...product, price, was: product.price };
}
