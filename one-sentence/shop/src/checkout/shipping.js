const FREE_OVER = 50;
const BASE = 4.5;
const PER_KILO = 1.2;

export function weightOf(items) {
  return items.reduce((kg, item) => {
    return kg + (item.weight ?? 0) * item.qty;
  }, 0);
}

export function shippingCost(items, total) {
  if (total >= FREE_OVER) return 0;
  return BASE + PER_KILO * weightOf(items);
}
