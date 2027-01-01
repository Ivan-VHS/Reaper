const MAX_PRIORITY = 100;
const MAX_SNOOZES = 20;
const MAX_DEPENDENCIES = 12;
const DIGEST_COOLDOWN_MS = 30 * 60 * 1000;
const NOTE_COOLDOWN_MS = 90 * 60 * 1000;

function boundedPriority(value) {
  return Math.max(0, Math.min(MAX_PRIORITY, value));
}

/**
 * Browser-host adapter for the normative Reaper policy in policy.rpr.
 * Record: [state, minutesUntilDue, priority, snoozeCount, consent, quietHours].
 */
export function evaluateMementoRecord(record) {
  if (!Array.isArray(record) || record.length !== 6) return ["invalid", "none", 0];
  const [state, minutesUntilDue, priority, snoozeCount, consent, quietHours] = record;
  if (
    typeof state !== "string" ||
    !Number.isFinite(minutesUntilDue) ||
    !Number.isFinite(priority) ||
    !Number.isInteger(snoozeCount) ||
    priority < 0 || priority > MAX_PRIORITY ||
    snoozeCount < 0 || snoozeCount > MAX_SNOOZES ||
    typeof consent !== "boolean" ||
    typeof quietHours !== "boolean"
  ) return ["invalid", "none", 0];

  if (state === "done") return ["completed", "none", 0];
  if (state === "waiting") {
    return minutesUntilDue <= 0
      ? ["waiting", "follow_up_due", boundedPriority(priority + 10)]
      : ["waiting", "dependency_hold", 0];
  }
  if (state === "blocked") return ["waiting", "dependency_hold", 0];
  if (state === "paused") return ["paused", "none", 0];
  if (state === "inbox") return ["inbox", "none", 0];
  if (state !== "active") return ["invalid", "none", 0];
  // Repeated deferral is an in-app planning signal, not a push notification.
  if (snoozeCount >= 3 && minutesUntilDue <= 120) return ["friction", "replan", 0];
  if (!consent) return ["consent_required", "none", 0];
  if (quietHours) return ["quiet_hours", "defer", 0];
  if (minutesUntilDue < 0) return ["overdue", "return_now", boundedPriority(priority + 40)];
  if (minutesUntilDue <= 15) return ["imminent", "gentle_nudge", boundedPriority(priority + 25)];
  if (minutesUntilDue <= 120) return ["upcoming", "heads_up", boundedPriority(priority + 10)];
  return ["settled", "none", priority];
}

export function dependencyIds(note) {
  if (Array.isArray(note?.dependsOnIds)) {
    return [...new Set(note.dependsOnIds.filter((id) => typeof id === "string" && id.length > 0))].slice(0, MAX_DEPENDENCIES);
  }
  return typeof note?.afterNoteId === "string" && note.afterNoteId ? [note.afterNoteId] : [];
}

export function dependenciesComplete(note, notes) {
  const ids = dependencyIds(note);
  if (!ids.length) return true;
  const byId = new Map(notes.map((item) => [item.id, item]));
  return ids.every((id) => byId.get(id)?.state === "done");
}

/** Return true when the proposed edges would introduce a dependency cycle. */
export function wouldCreateDependencyCycle(noteId, proposedDependencyIds, notes) {
  const proposed = [...new Set(proposedDependencyIds)];
  if (proposed.includes(noteId)) return true;
  if (proposed.length > MAX_DEPENDENCIES) return true;

  const byId = new Map(notes.map((item) => [item.id, item]));
  const visiting = new Set();
  const visited = new Set();
  function reachesTarget(currentId) {
    if (currentId === noteId) return true;
    if (visiting.has(currentId)) return false;
    if (visited.has(currentId)) return false;
    visiting.add(currentId);
    const current = byId.get(currentId);
    for (const dependencyId of dependencyIds(current)) {
      if (reachesTarget(dependencyId)) return true;
    }
    visiting.delete(currentId);
    visited.add(currentId);
    return false;
  }
  return proposed.some(reachesTarget);
}

export function isWithinQuietHours(now, quietHours) {
  if (!quietHours?.enabled) return false;
  const start = parseClock(quietHours.start);
  const end = parseClock(quietHours.end);
  if (start === null || end === null || start === end) return false;
  const date = new Date(now);
  const current = date.getHours() * 60 + date.getMinutes();
  return start < end ? current >= start && current < end : current >= start || current < end;
}

function parseClock(value) {
  if (typeof value !== "string" || !/^([01]\d|2[0-3]):[0-5]\d$/.test(value)) return null;
  const [hours, minutes] = value.split(":").map(Number);
  return hours * 60 + minutes;
}

/** Build one calm digest. External waits only enter after their explicit follow-up time. */
export function buildNotificationDigest(notes, now, preferences = {}) {
  if (!preferences.notificationsEnabled) return { status: "disabled", items: [], remaining: 0 };
  if (preferences.digestEnabled === false) return { status: "digest_disabled", items: [], remaining: 0 };
  if (isWithinQuietHours(now, preferences.quietHours)) return { status: "quiet_hours", items: [], remaining: 0 };
  if (Number.isFinite(preferences.lastDigestAt) && now - preferences.lastDigestAt < DIGEST_COOLDOWN_MS) {
    return { status: "throttled", items: [], remaining: 0 };
  }

  const candidates = [];
  for (const note of notes) {
    if (!note || note.state !== "active" || !note.dueAt) continue;
    const dueAt = Date.parse(note.dueAt);
    if (!Number.isFinite(dueAt)) continue;
    if (Number.isFinite(note.lastNotifiedAt) && now - note.lastNotifiedAt < NOTE_COOLDOWN_MS) continue;
    const minutesUntilDue = Math.floor((dueAt - now) / 60000);
    const decision = evaluateMementoRecord([
      note.state,
      minutesUntilDue,
      note.priority,
      note.snoozeCount ?? 0,
      true,
      false,
    ]);
    if (decision[1] === "return_now" || decision[1] === "gentle_nudge") {
      candidates.push({ id: note.id, title: note.title, state: decision[0], priority: decision[2] });
    }
  }

  candidates.sort((left, right) => right.priority - left.priority || left.title.localeCompare(right.title, "ru"));
  if (candidates.length === 0) return { status: "empty", items: [], remaining: 0 };
  return { status: "ready", items: candidates.slice(0, 3), remaining: Math.max(0, candidates.length - 3) };
}

export const MEMENTO_POLICY_LIMITS = Object.freeze({
  digestCooldownMs: DIGEST_COOLDOWN_MS,
  noteCooldownMs: NOTE_COOLDOWN_MS,
  maxPriority: MAX_PRIORITY,
  maxSnoozes: MAX_SNOOZES,
  maxDependencies: MAX_DEPENDENCIES,
  reframeAfterSnoozes: 3,
});
