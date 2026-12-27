export function send(res, status, body) {
  res.writeHead(status, { 'content-type': 'application/json' });
  res.end(JSON.stringify(body));
}

export async function readJson(req) {
  let text = '';
  for await (const chunk of req) text += chunk;
  try {
    return JSON.parse(text || '{}');
  } catch {
    throw Object.assign(new Error('bad json'), { status: 400 });
  }
}

export function onError(err, req, res) {
  const status = err.status ?? 500;
  send(res, status, { error: err.message });
}
