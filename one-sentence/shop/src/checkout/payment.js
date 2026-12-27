import { retry } from '../lib/retry.js';

export class PaymentError extends Error {
  constructor(reason) {
    super(`payment declined: ${reason}`);
    this.reason = reason;
  }
}

export async function charge(gateway, card, amount) {
  if (amount === 0) return { id: 'free', amount };
  const send = () => gateway.charge({ card, amount });
  const result = await retry(send, { times: 3 });
  if (!result.ok) throw new PaymentError(result.reason);
  return { id: result.id, amount };
}
