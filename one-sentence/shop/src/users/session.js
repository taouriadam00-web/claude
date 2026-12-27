const HOUR = 60 * 60 * 1000;

export function openSession(user, now) {
  return { user: user.id, opened: now, seen: now };
}

export function isAlive(session, now) {
  return now - session.seen < HOUR;
}

export function touch(session, now) {
  if (!isAlive(session, now)) return null;
  return { ...session, seen: now };
}
