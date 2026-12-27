import { checkout } from '../checkout/checkout.js';
import { loadCart, saveCart } from '../cart/storage.js';
import { addItem, createCart } from '../cart/cart.js';
import { send, readJson } from './http.js';

export function routes(app, deps) {
  app.get('/cart', (req, res) => {
    send(res, 200, loadCart(req.store) ?? createCart(req.id));
  });

  app.post('/cart/items', async (req, res) => {
    const { product, qty } = await readJson(req);
    const cart = loadCart(req.store) ?? createCart(req.id);
    saveCart(req.store, addItem(cart, product, qty));
    send(res, 201, cart);
  });

  app.post('/checkout', async (req, res) => {
    const { card } = await readJson(req);
    const order = await checkout(loadCart(req.store), card, deps);
    send(res, 201, order);
  });
}
