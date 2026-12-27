export function available(stock, sku) {
  return stock.get(sku) ?? 0;
}

export function reserve(stock, items) {
  for (const { sku, qty } of items) {
    if (available(stock, sku) < qty) {
      throw new Error(`out of stock: ${sku}`);
    }
  }
  const hold = items.map(({ sku, qty }) => ({ sku, qty }));
  for (const { sku, qty } of hold) {
    stock.set(sku, available(stock, sku) - qty);
  }
  return hold;
}

export function release(stock, hold) {
  for (const { sku, qty } of hold) {
    stock.set(sku, available(stock, sku) + qty);
  }
}
