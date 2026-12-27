import test from 'node:test';
import assert from 'node:assert/strict';
import { round, format, parse } from '../src/lib/money.js';
import { retry } from '../src/lib/retry.js';
import { createBus } from '../src/lib/events.js';
import { validate, required, email } from '../src/lib/validate.js';
import { Cache } from '../src/lib/cache.js';

test('rounds to cents', () => {
  assert.equal(round(1.005), 1.01);
});
test('formats money', () => {
  assert.equal(format(3), '3.00 EUR');
});
test('parses money', () => {
  assert.equal(parse('3.50 EUR'), 3.5);
});
test('retries then succeeds', async () => {
  const task = async (n) => {
    if (n < 3) throw new Error('busy');
    return n;
  };
  assert.equal(await retry(task, { times: 3 }), 3);
});
test('gives up in the end', async () => {
  const task = async () => { throw new Error('down'); };
  await assert.rejects(retry(task, { times: 2 }), /down/);
});
test('events reach handlers', () => {
  const bus = createBus();
  let got = 0;
  bus.on('paid', (n) => { got = n; });
  bus.emit('paid', 5);
  assert.equal(got, 5);
});
test('reports bad email', () => {
  const rules = { email: [required, email] };
  assert.deepEqual(validate(rules, { email: 'x' }), { email: 'not an email' });
});
test('cache drops oldest', () => {
  const cache = new Cache(1);
  cache.set('a', 1);
  cache.set('b', 2);
  assert.equal(cache.get('a'), undefined);
});
