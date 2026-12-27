const wait = (ms) => new Promise((ok) => setTimeout(ok, ms));

export async function retry(task, { times, delay = 0 }) {
  let last;
  for (let n = 1; n <= times; n++) {
    try {
      return await task(n);
    } catch (err) {
      last = err;
      if (n < times) await wait(delay * n);
    }
  }
  throw last;
}
