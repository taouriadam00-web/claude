export class Cache {
  constructor(limit, now = Date.now) {
    this.limit = limit;
    this.now = now;
    this.map = new Map();
  }

  set(key, value, ttl = Infinity) {
    this.map.delete(key);
    this.map.set(key, { value, dies: this.now() + ttl });
    if (this.map.size > this.limit) {
      const oldest = this.map.keys().next().value;
      this.map.delete(oldest);
    }
  }

  get(key) {
    const hit = this.map.get(key);
    if (!hit) return undefined;
    if (hit.dies <= this.now()) {
      this.map.delete(key);
      return undefined;
    }
    return hit.value;
  }
}
