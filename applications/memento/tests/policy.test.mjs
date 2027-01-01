import test from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { dirname, resolve } from "node:path";
import { buildNotificationDigest, dependenciesComplete, dependencyIds, evaluateMementoRecord, isWithinQuietHours, wouldCreateDependencyCycle } from "../policy.js";

const here = dirname(fileURLToPath(import.meta.url));
const vectors = JSON.parse(readFileSync(resolve(here, "../policy-vectors.v1.json"), "utf8"));

for (const vector of vectors.cases) {
  test(`Reaper policy vector: ${vector.id}`, () => {
    assert.deepEqual(evaluateMementoRecord(vector.record), vector.expected);
  });
}

test("quiet hours support a window that crosses midnight", () => {
  const atNight = new Date("2026-12-05T23:15:00").getTime();
  const beforeEnd = new Date("2026-12-06T07:59:00").getTime();
  const afterEnd = new Date("2026-12-06T08:01:00").getTime();
  const quietHours = { enabled: true, start: "22:00", end: "08:00" };
  assert.equal(isWithinQuietHours(atNight, quietHours), true);
  assert.equal(isWithinQuietHours(beforeEnd, quietHours), true);
  assert.equal(isWithinQuietHours(afterEnd, quietHours), false);
});

test("digest bundles eligible notes and ranks them without waking waiting cards", () => {
  const now = new Date("2026-12-05T10:00:00").getTime();
  const notes = [
    { id: "a", title: "A", state: "active", dueAt: new Date(now + 4 * 60_000).toISOString(), priority: 80, snoozeCount: 0 },
    { id: "b", title: "B", state: "active", dueAt: new Date(now - 2 * 60_000).toISOString(), priority: 50, snoozeCount: 0 },
    { id: "c", title: "C", state: "waiting", dueAt: new Date(now - 1 * 60_000).toISOString(), priority: 100, snoozeCount: 0 },
    { id: "d", title: "D", state: "done", dueAt: new Date(now - 1 * 60_000).toISOString(), priority: 100, snoozeCount: 0 },
  ];
  const digest = buildNotificationDigest(notes, now, { notificationsEnabled: true, quietHours: { enabled: false }, lastDigestAt: null });
  assert.equal(digest.status, "ready");
  assert.deepEqual(digest.items.map((item) => item.id), ["a", "b"]);
  assert.equal(digest.remaining, 0);
});

test("digest cooldown prevents repeated attention bursts", () => {
  const now = Date.now();
  const digest = buildNotificationDigest([
    { id: "a", title: "A", state: "active", dueAt: new Date(now - 60_000).toISOString(), priority: 90, snoozeCount: 0 },
  ], now, { notificationsEnabled: true, quietHours: { enabled: false }, lastDigestAt: now - 1_000 });
  assert.equal(digest.status, "throttled");
  assert.deepEqual(digest.items, []);
});

test("invalid due dates and recently notified notes do not enter a digest", () => {
  const now = Date.now();
  const digest = buildNotificationDigest([
    { id: "bad", title: "Bad", state: "active", dueAt: "not-a-date", priority: 50, snoozeCount: 0 },
    { id: "recent", title: "Recent", state: "active", dueAt: new Date(now - 60_000).toISOString(), priority: 50, snoozeCount: 0, lastNotifiedAt: now - 2_000 },
  ], now, { notificationsEnabled: true, quietHours: { enabled: false }, lastDigestAt: null });
  assert.equal(digest.status, "empty");
});

test("multiple prerequisites remain blocked until every linked sticker is done", () => {
  const notes = [
    { id: "a", state: "done" },
    { id: "b", state: "active" },
    { id: "c", state: "blocked", dependsOnIds: ["a", "b"] },
  ];
  assert.deepEqual(dependencyIds(notes[2]), ["a", "b"]);
  assert.equal(dependenciesComplete(notes[2], notes), false);
  notes[1].state = "done";
  assert.equal(dependenciesComplete(notes[2], notes), true);
});

test("legacy single dependency migrates to the normalized dependency list", () => {
  assert.deepEqual(dependencyIds({ id: "x", afterNoteId: "parent" }), ["parent"]);
});

test("dependency cycles are rejected before committing the graph", () => {
  const notes = [
    { id: "a", dependsOnIds: ["b"] },
    { id: "b", dependsOnIds: ["c"] },
    { id: "c", dependsOnIds: [] },
    { id: "d", dependsOnIds: [] },
  ];
  assert.equal(wouldCreateDependencyCycle("c", ["a"], notes), true);
  assert.equal(wouldCreateDependencyCycle("c", ["b"], notes), true);
  assert.equal(wouldCreateDependencyCycle("c", ["d"], notes), false);
  assert.equal(wouldCreateDependencyCycle("c", ["c"], notes), true);
});

test("three postponements trigger a reframe instead of another notification", () => {
  const now = new Date("2026-12-05T10:00:00").getTime();
  const digest = buildNotificationDigest([
    { id: "stuck", title: "Stuck", state: "active", dueAt: new Date(now - 60_000).toISOString(), priority: 95, snoozeCount: 3 },
    { id: "ready", title: "Ready", state: "active", dueAt: new Date(now - 60_000).toISOString(), priority: 70, snoozeCount: 0 },
  ], now, { notificationsEnabled: true, digestEnabled: true, quietHours: { enabled: false } });
  assert.deepEqual(digest.items.map((item) => item.id), ["ready"]);
});

test("disabled digest is a hard stop even when system notification permission exists", () => {
  const digest = buildNotificationDigest([], Date.now(), { notificationsEnabled: true, digestEnabled: false });
  assert.equal(digest.status, "digest_disabled");
});

test("external waiting wakes only when its explicit checkpoint is due", () => {
  assert.deepEqual(evaluateMementoRecord(["waiting", 1, 70, 0, true, false]), ["waiting", "dependency_hold", 0]);
  assert.deepEqual(evaluateMementoRecord(["waiting", 0, 70, 0, true, false]), ["waiting", "follow_up_due", 80]);
  assert.deepEqual(evaluateMementoRecord(["waiting", -30, 70, 0, false, true]), ["waiting", "follow_up_due", 80]);
});

test("missing or excessive dependency identifiers remain bounded", () => {
  const twelve = Array.from({ length: 12 }, (_, index) => `n${index}`);
  assert.equal(dependencyIds({ dependsOnIds: [...twelve, "n13"] }).length, 12);
  assert.equal(dependenciesComplete({ dependsOnIds: ["missing"] }, []), false);
});

test("dependency blocks do not behave like timed external waits", () => {
  assert.deepEqual(evaluateMementoRecord(["blocked", -1, 90, 0, true, false]), ["waiting", "dependency_hold", 0]);
  assert.deepEqual(evaluateMementoRecord(["waiting", -1, 90, 0, true, false]), ["waiting", "follow_up_due", 100]);
});

test("MEMENTO shell keeps accessible controls and visible keyboard focus", () => {
  const styles = readFileSync(resolve(here, "../styles-part-4.css"), "utf8");
  assert.match(styles, /\.nav-item\s*\{\s*min-height:\s*44px/);
  assert.match(styles, /\.icon-button,\s*\.avatar\s*\{\s*width:\s*44px;\s*height:\s*44px/);
  assert.match(styles, /outline:\s*3px solid var\(--accent\)/);
});
