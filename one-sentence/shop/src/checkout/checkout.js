import { amountDue } from './total.js';
import { reserve, release } from '../catalog/stock.js';
import { charge } from './payment.js';
import { createOrder } from '../orders/order.js';

export async function checkout(cart, card, deps) {
  if (cart.items.length === 0) {
    throw new Error('cart is empty');
  }
  const due = amountDue(cart, deps.discount);
  const hold = reserve(deps.stock, cart.items);
  try {
    const payment = await charge(deps.gateway, card, due);
    return createOrder(cart, payment, due);
  } catch (err) {
    release(deps.stock, hold);
    throw err;
  }
}
