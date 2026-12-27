const words = (text) => text.toLowerCase().split(/\W+/);

export function score(product, query) {
  const have = new Set(words(product.name));
  return words(query).filter((w) => have.has(w)).length;
}

export function search(products, query) {
  return products
    .map((product) => ({ product, hits: score(product, query) }))
    .filter((entry) => entry.hits > 0)
    .sort((a, b) => b.hits - a.hits)
    .map((entry) => entry.product);
}
