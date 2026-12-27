export function createBus() {
  const handlers = new Map();

  function on(name, handler) {
    if (!handlers.has(name)) handlers.set(name, new Set());
    handlers.get(name).add(handler);
    return () => handlers.get(name).delete(handler);
  }

  function emit(name, payload) {
    const list = handlers.get(name) ?? [];
    for (const handler of list) handler(payload);
    return list.size ?? 0;
  }

  return { on, emit };
}
