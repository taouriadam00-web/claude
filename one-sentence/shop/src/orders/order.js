let next = 1000;

export function createOrder(cart, payment, total) {
  return {
    id: ++next,
    items: cart.items.map((item) => ({ ...item })),
    total,
    payment: payment.id,
    status: 'paid',
  };
}

const STEPS = ['paid', 'packed', 'shipped', 'delivered'];

export function advance(order) {
  const at = STEPS.indexOf(order.status);
  if (at === STEPS.length - 1) return order;
  return { ...order, status: STEPS[at + 1] };
}

export function canCancel(order) {
  return STEPS.indexOf(order.status) < 2;
}
