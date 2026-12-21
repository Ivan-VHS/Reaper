import { buildNotificationDigest, dependenciesComplete, dependencyIds, evaluateMementoRecord, isWithinQuietHours, wouldCreateDependencyCycle } from "./policy.js";

const STORAGE_KEY = "memento.workspace.v2";
const WORKSPACE_SCHEMA = "memento.workspace/v2";
const LEGACY_SCHEMAS = new Set(["memento.workspace/v1", "pulsa.workspace.v1"]);
const APP_VERSION = "1.0.0-FINAL";
const MAX_WORKSPACE_BYTES = 5 * 1024 * 1024;
const MAX_WORKSPACE_NOTES = 2_000;
const $ = (selector, root = document) => root.querySelector(selector);
const $$ = (selector, root = document) => [...root.querySelectorAll(selector)];

const state = {
  notes: [],
  view: "focus",
  layout: "grid",
  sortHigh: true,
  query: "",
  toastTimer: null,
  preferences: {
    notificationsEnabled: false,
    lastDigestAt: null,
    quietHours: { enabled: true, start: "22:00", end: "08:00" },
    digestEnabled: true,
  },
};

function makeId() {
  return globalThis.crypto?.randomUUID?.() ?? `m-${Date.now()}-${Math.random().toString(16).slice(2, 8)}`;
}

function plusMinutes(minutes) {
  return new Date(Date.now() + minutes * 60_000).toISOString();
}

function tomorrowAt(hour = 9, minute = 30) {
  const value = new Date();
  value.setDate(value.getDate() + 1);
  value.setHours(hour, minute, 0, 0);
  return value.toISOString();
}

function sampleNotes() {
  return [
    {
      id: "m-release-check", title: "Сверить релизный пакет", body: "Проверить заметки, контрольные суммы и финальные артефакты перед публикацией.", kind: "action", state: "active", dueAt: plusMinutes(22), priority: 88, snoozeCount: 0, color: "lilac", waitingFor: "", dependsOnIds: [], repeat: "none", microStep: "", events: [{ type: "created", at: Date.now() - 86_400_000 }], createdAt: Date.now() - 86_400_000, lastNotifiedAt: null,
    },
    {
      id: "m-team-reply", title: "Дождаться ответа по интеграции", body: "Не держать это в голове: вернуться к обсуждению, когда появится ответ.", kind: "waiting", state: "waiting", dueAt: tomorrowAt(10, 0), priority: 60, snoozeCount: 0, color: "mint", waitingFor: "Ответ команды", dependsOnIds: [], repeat: "none", microStep: "", events: [{ type: "created", at: Date.now() - 43_200_000 }], createdAt: Date.now() - 43_200_000, lastNotifiedAt: null,
    },
    {
      id: "m-capture-flow", title: "Набросать сценарий второго экрана", body: "Собрать три состояния: тихий режим, связанное ожидание и возвращение к делу.", kind: "idea", state: "blocked", dueAt: "", priority: 35, snoozeCount: 0, color: "butter", waitingFor: "", dependsOnIds: ["m-release-check"], repeat: "none", microStep: "Сделать черновой wireframe одного экрана", events: [{ type: "created", at: Date.now() - 7_200_000 }], createdAt: Date.now() - 7_200_000, lastNotifiedAt: null,
    },
    {
      id: "m-map-flow", title: "Разложить задачи по связям", body: "Сначала закрыть релизную проверку, затем вернуться к этому плану.", kind: "action", state: "active", dueAt: plusMinutes(105), priority: 58, snoozeCount: 1, color: "peach", waitingFor: "", dependsOnIds: [], repeat: "none", microStep: "", events: [{ type: "created", at: Date.now() - 18_000_000 }], createdAt: Date.now() - 18_000_000, lastNotifiedAt: null,
    },
  ];
}

function normalizePreferences(value) {
  const source = value && typeof value === "object" && !Array.isArray(value) ? value : {};
  const quiet = source.quietHours && typeof source.quietHours === "object" && !Array.isArray(source.quietHours) ? source.quietHours : {};
  const validClock = (clock, fallback) => typeof clock === "string" && /^([01]\d|2[0-3]):[0-5]\d$/.test(clock) ? clock : fallback;
  return {
    notificationsEnabled: source.notificationsEnabled === true,
    lastDigestAt: Number.isFinite(source.lastDigestAt) ? source.lastDigestAt : null,
    quietHours: {
      enabled: quiet.enabled !== false,
      start: validClock(quiet.start, "22:00"),
      end: validClock(quiet.end, "08:00"),
    },
    digestEnabled: source.digestEnabled !== false,
  };
}

function normalizeNote(note) {
  const dependsOnIds = dependencyIds(note).filter((id) => id !== note.id);
  const allowedColors = new Set(["butter", "mint", "lilac", "peach", "sky"]);
  const normalized = {
    ...note,
    id: note.id.slice(0, 128),
    title: note.title.trim().slice(0, 90),
    body: typeof note.body === "string" ? note.body.slice(0, 420) : "",
    kind: ["idea", "action", "waiting", "reference", "ritual"].includes(note.kind) ? note.kind : "action",
    state: ["active", "inbox", "waiting", "blocked", "done"].includes(note.state) ? note.state : "inbox",
    dueAt: typeof note.dueAt === "string" && Number.isFinite(Date.parse(note.dueAt)) ? note.dueAt : "",
    priority: Number.isFinite(note.priority) ? Math.max(0, Math.min(100, note.priority)) : 60,
    color: allowedColors.has(note.color) ? note.color : "butter",
    waitingFor: typeof note.waitingFor === "string" ? note.waitingFor.slice(0, 120) : "",
    dependsOnIds,
    repeat: ["none", "daily", "weekly"].includes(note.repeat) ? note.repeat : "none",
    microStep: typeof note.microStep === "string" ? note.microStep.slice(0, 120) : "",
    events: Array.isArray(note.events) ? note.events.filter((event) => event && typeof event.type === "string" && Number.isFinite(event.at)).slice(-20) : [],
    snoozeCount: Number.isInteger(note.snoozeCount) ? Math.max(0, Math.min(20, note.snoozeCount)) : 0,
    createdAt: Number.isFinite(note.createdAt) ? note.createdAt : Date.now(),
    lastNotifiedAt: Number.isFinite(note.lastNotifiedAt) ? note.lastNotifiedAt : null,
  };
  delete normalized.afterNoteId;
  return normalized;
}

function prepareWorkspaceNotes(rawNotes, { strict = false } = {}) {
  if (!Array.isArray(rawNotes) || !rawNotes.every(isValidNote)) {
    throw new Error("В наборе стикеров есть запись с недопустимой структурой.");
  }
  const ids = rawNotes.map((note) => note.id);
  if (new Set(ids).size !== ids.length) throw new Error("Обнаружены повторяющиеся идентификаторы стикеров.");
  const knownIds = new Set(ids);
  const prepared = rawNotes.map(normalizeNote);
  for (const note of prepared) {
    const raw = rawNotes.find((item) => item.id === note.id);
    const rawDependencies = dependencyIds(raw);
    if (rawDependencies.includes(note.id) && strict) throw new Error(`Стикер «${note.title}» ссылается сам на себя.`);
    const missing = rawDependencies.filter((id) => !knownIds.has(id));
    if ((missing.length || rawDependencies.includes(note.id)) && strict) {
      throw new Error(`Стикер «${note.title}» ссылается на недопустимую связь.`);
    }
    if (missing.length || rawDependencies.includes(note.id)) {
      note.dependsOnIds = rawDependencies.filter((id) => knownIds.has(id) && id !== note.id);
      appendEvent(note, "dependency_repaired", "Удалена самоссылка или связь с отсутствующим стикером");
    }
  }

  // Validate links against an initially empty graph so legacy/corrupt cycles
  // can be repaired deterministically without stranding the whole workspace.
  const graph = prepared.map((note) => ({ ...note, dependsOnIds: [] }));
  for (let index = 0; index < prepared.length; index += 1) {
    const note = prepared[index];
    const proposed = dependencyIds(note);
    if (wouldCreateDependencyCycle(note.id, proposed, graph)) {
      if (strict) throw new Error(`Связи стикера «${note.title}» образуют цикл.`);
      appendEvent(graph[index], "dependency_repaired", "Удалена циклическая связь");
      graph[index].dependsOnIds = [];
    } else {
      graph[index].dependsOnIds = proposed;
    }
  }
  for (const note of graph) {
    const ready = dependenciesComplete(note, graph);
    if (note.state === "active" && !ready) note.state = "blocked";
    if (note.state === "blocked" && ready) {
      if (strict) throw new Error(`Состояние стикера «${note.title}» не совпадает с его связями.`);
      note.state = note.waitingFor && note.waitingFor !== "Связанные стикеры" ? "waiting" : "active";
      if (note.waitingFor === "Связанные стикеры") note.waitingFor = "";
      appendEvent(note, "awakened", "Восстановлено после проверки зависимостей");
    }
  }
  return graph;
}

function loadWorkspace() {
  try {
    const raw = localStorage.getItem(STORAGE_KEY) ?? localStorage.getItem("memento.workspace.v1") ?? localStorage.getItem("pulsa.workspace.v1");
    if (!raw) {
      state.notes = sampleNotes();
      saveWorkspace();
      return;
    }
    const data = JSON.parse(raw);
    if ((!LEGACY_SCHEMAS.has(data.schema) && data.schema !== WORKSPACE_SCHEMA) || !Array.isArray(data.notes)) {
      throw new Error("Формат хранилища не поддерживается.");
    }
    state.notes = prepareWorkspaceNotes(data.notes);
    state.preferences = normalizePreferences(data.preferences);
    saveWorkspace();
  } catch (error) {
    state.notes = sampleNotes();
    notify(`Не удалось прочитать хранилище: ${error.message}. Открыты демонстрационные данные.`);
  }
}

function isValidNote(note) {
  return Boolean(note && typeof note === "object" && !Array.isArray(note) &&
    typeof note.id === "string" && note.id.length > 0 && note.id.length <= 128 &&
    typeof note.title === "string" && note.title.trim().length > 0 && note.title.length <= 90 &&
    ["active", "inbox", "waiting", "blocked", "done"].includes(note.state) &&
    (note.body === undefined || (typeof note.body === "string" && note.body.length <= 420)) &&
    (note.dueAt === undefined || note.dueAt === "" || (typeof note.dueAt === "string" && Number.isFinite(Date.parse(note.dueAt)))) &&
    (note.dependsOnIds === undefined || (Array.isArray(note.dependsOnIds) && note.dependsOnIds.length <= 12 && note.dependsOnIds.every((id) => typeof id === "string" && id.length <= 128))) &&
    (note.afterNoteId === undefined || typeof note.afterNoteId === "string"));
}

function appendEvent(note, type, details = "") {
  const events = Array.isArray(note.events) ? note.events : [];
  events.push({ type, details, at: Date.now() });
  note.events = events.slice(-20);
}

function saveWorkspace() {
  try {
    const snapshot = JSON.stringify({
      schema: WORKSPACE_SCHEMA,
      appVersion: APP_VERSION,
      notes: state.notes,
      preferences: state.preferences,
    });
    localStorage.setItem(STORAGE_KEY, snapshot);
    return true;
  } catch (error) {
    console.error("MEMENTO could not persist the local workspace:", error);
    notify("Не удалось сохранить изменения в браузере. Освободи место или экспортируй резервную копию.");
    return false;
  }
}

function escapeHtml(value) {
  return String(value ?? "").replace(/[&<>"']/g, (character) => ({
    "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;",
  })[character]);
}

function localDateTimeValue(iso) {
  if (!iso) return "";
  const date = new Date(iso);
  if (!Number.isFinite(date.getTime())) return "";
  const offset = date.getTimezoneOffset() * 60_000;
  return new Date(date.getTime() - offset).toISOString().slice(0, 16);
}

function fromLocalDateTime(value) {
  if (!value) return "";
  const date = new Date(value);
  return Number.isFinite(date.getTime()) ? date.toISOString() : "";
}

function minutesUntil(note, now = Date.now()) {
  if (!note.dueAt) return 999_999;
  const dueAt = Date.parse(note.dueAt);
  return Number.isFinite(dueAt) ? Math.floor((dueAt - now) / 60_000) : 999_999;
}

function decisionFor(note, now = Date.now()) {
  return evaluateMementoRecord([
    note.state,
    minutesUntil(note, now),
    note.priority,
    note.snoozeCount ?? 0,
    true,
    isWithinQuietHours(now, state.preferences.quietHours),
  ]);
}

function friendlyDue(note, now = Date.now()) {
  if (!note.dueAt) return "Без даты возвращения";
  const due = new Date(note.dueAt);
  if (!Number.isFinite(due.getTime())) return "Дата не задана";
  const mins = Math.floor((due.getTime() - now) / 60_000);
  if (mins < 0) return `Просрочено на ${durationLabel(Math.abs(mins))}`;
  if (mins <= 1) return "Пора вернуться";
  if (mins < 60) return `Через ${mins} мин`;
  const today = new Date(now);
  const sameDay = due.toDateString() === today.toDateString();
  const tomorrow = new Date(now);
  tomorrow.setDate(tomorrow.getDate() + 1);
  const tomorrowDay = due.toDateString() === tomorrow.toDateString();
  const time = due.toLocaleTimeString("ru-RU", { hour: "2-digit", minute: "2-digit" });
  if (sameDay) return `Сегодня, ${time}`;
  if (tomorrowDay) return `Завтра, ${time}`;
  return due.toLocaleDateString("ru-RU", { day: "numeric", month: "short" }) + `, ${time}`;
}

function durationLabel(minutes) {
  if (minutes < 60) return `${minutes} мин`;
  const hours = Math.floor(minutes / 60);
  const rest = minutes % 60;
  return rest ? `${hours} ч ${rest} мин` : `${hours} ч`;
}

const KIND_LABELS = Object.freeze({ idea: "Идея", action: "Действие", waiting: "Ожидание", reference: "Память", ritual: "Ритуал" });

function statusLabel(note, decision) {
  if (note.state === "done") return "Завершено";
  if (note.state === "waiting") return "Внешнее ожидание";
  if (note.state === "blocked") return "Ждёт связей";
  if (note.state === "inbox") return "Входящие";
  if (decision[0] === "friction") return "Нужен другой подход";
  if (decision[0] === "overdue") return "Пора вернуться";
  if (decision[0] === "imminent") return "Скоро";
  return "В работе";
}

function renderCard(note, now) {
  const decision = decisionFor(note, now);
  const urgent = decision[0] === "overdue";
  const soon = decision[0] === "imminent";
  const related = dependencyIds(note).map((id) => state.notes.find((candidate) => candidate.id === id)).filter(Boolean);
  const waitingText = (note.state === "waiting" || note.state === "blocked") && note.waitingFor ? `Ждём: ${escapeHtml(note.waitingFor)}` : "";
  const relationText = related.length
    ? `<div class="relation-line">↳ <span>После всех:</span> ${related.slice(0, 2).map((item) => escapeHtml(item.title)).join(" · ")}${related.length > 2 ? ` +${related.length - 2}` : ""}</div>`
    : "";
  const microStep = note.microStep ? `<div class="micro-step"><span>ПЕРВЫЙ ШАГ</span>${escapeHtml(note.microStep)}</div>` : "";
  const lastEvent = Array.isArray(note.events) && note.events.length ? note.events[note.events.length - 1] : null;
  const history = lastEvent ? `<div class="history-line">${escapeHtml(eventLabel(lastEvent.type))} · ${escapeHtml(relativeTime(lastEvent.at, now))}</div>` : "";
  const actions = note.state === "done"
    ? `<button class="card-action" data-action="reopen" data-id="${escapeHtml(note.id)}" title="Вернуть в работу" aria-label="Вернуть в работу">↶</button>`
    : (note.state === "waiting" || note.state === "blocked")
      ? `<button class="card-action" data-action="resume" data-id="${escapeHtml(note.id)}" title="Проверить готовность" aria-label="Проверить готовность">↗</button>`
      : `${decision[0] === "friction" ? `<button class="card-action reframe" data-action="reframe" data-id="${escapeHtml(note.id)}" title="Уменьшить следующий шаг" aria-label="Пересобрать задачу">↗</button>` : ""}<button class="card-action" data-action="snooze" data-id="${escapeHtml(note.id)}" title="Отложить на 15 минут" aria-label="Отложить на 15 минут">◷</button><button class="card-action complete" data-action="complete" data-id="${escapeHtml(note.id)}" title="Завершить" aria-label="Завершить">✓</button>`;
  const repeatLabel = note.repeat === "daily" ? "Каждый день" : note.repeat === "weekly" ? "Каждую неделю" : "";
  return `<article class="note-card" data-id="${escapeHtml(note.id)}" data-color="${escapeHtml(note.color || "butter")}">
    <div class="card-top"><span class="note-tag">${escapeHtml(KIND_LABELS[note.kind] || "Действие")}</span><span class="state-chip">${statusLabel(note, decision)}</span><button class="card-menu" data-action="edit" data-id="${escapeHtml(note.id)}" aria-label="Изменить стикер">···</button></div>
    <h3>${escapeHtml(note.title)}</h3><p>${waitingText || escapeHtml(note.body || "Контекст появится здесь, когда он понадобится.")}</p>
    ${microStep}${relationText}${history}
    <div class="note-meta"><span class="due-chip ${urgent ? "is-urgent" : soon ? "is-soon" : ""}"><span aria-hidden="true">◷</span>${escapeHtml(note.state === "blocked" ? "Ждёт завершения связей" : note.state === "waiting" ? "Ждёт события" : note.state === "done" ? "Зафиксирован итог" : friendlyDue(note, now))}${repeatLabel ? ` · ${repeatLabel}` : ""}</span><div class="card-actions">${actions}</div></div>
  </article>`;
}

function eventLabel(type) {
  return ({ created: "Создано", edited: "Обновлено", snoozed: "Перенесено", completed: "Завершено", awakened: "Разблокировано", reframed: "Шаг пересобран", reopened: "Возвращено", recurrence: "Следующий цикл", follow_up_due: "Наступил срок возврата", dependency_repaired: "Связи восстановлены" })[type] || "Изменение";
}

function relativeTime(timestamp, now) {
  const elapsed = Math.max(0, Math.floor((now - Number(timestamp || now)) / 60000));
  if (elapsed < 1) return "только что";
  if (elapsed < 60) return `${elapsed} мин назад`;
  if (elapsed < 1440) return `${Math.floor(elapsed / 60)} ч назад`;
  return `${Math.floor(elapsed / 1440)} д назад`;
}

const viewConfig = {
  focus: { crumb: "МОЙ ПУЛЬС", title: "На радаре", kicker: "ТВОЯ СИСТЕМА", subtitle: "Не просто записывай. Дай каждой мысли правильный момент вернуться.", headline: "Всё важное — <em>живое.</em>" },
  inbox: { crumb: "ВХОДЯЩИЕ", title: "Пойманные мысли", kicker: "БЕЗ ДАВЛЕНИЯ", subtitle: "Сначала зафиксируй. Решить можно позже.", headline: "Мысли без <em>давления.</em>" },
  waiting: { crumb: "ОЖИДАНИЕ", title: "Ждут своего сигнала", kicker: "НЕ ДЕРЖИ В ГОЛОВЕ", subtitle: "Возвращение наступит после события, а не по случайному таймеру.", headline: "Время придёт <em>само.</em>" },
  constellation: { crumb: "СВЯЗИ", title: "Система связей", kicker: "ПРИЧИНЫ И СЛЕДСТВИЯ", subtitle: "Один стикер может разбудить следующий.", headline: "Мысли связаны <em>между собой.</em>" },
  done: { crumb: "ЗАВЕРШЕНО", title: "Следы результата", kicker: "ЗАКРЫТЫЕ ЦИКЛЫ", subtitle: "Завершённое остаётся в памяти, но больше не требует внимания.", headline: "Результат <em>сохранён.</em>" },
};

function visibleNotes(now) {
  const query = state.query.trim().toLocaleLowerCase("ru-RU");
  let result = state.notes.filter((note) => {
    if (state.view === "focus" && note.state !== "active") return false;
    if (state.view === "inbox" && note.state !== "inbox") return false;
    if (state.view === "waiting" && !["waiting", "blocked"].includes(note.state)) return false;
    if (state.view === "done" && note.state !== "done") return false;
    if (query && !`${note.title} ${note.body} ${note.waitingFor}`.toLocaleLowerCase("ru-RU").includes(query)) return false;
    return true;
  });
  if (state.view === "constellation") {
    result = state.notes.filter((note) => note.state !== "done" && (!query || `${note.title} ${note.body}`.toLocaleLowerCase("ru-RU").includes(query)));
  }
  result.sort((left, right) => {
    if (state.view === "constellation") {
      const leftLinked = dependencyIds(left).length > 0;
      const rightLinked = dependencyIds(right).length > 0;
      if (leftLinked !== rightLinked) return Number(rightLinked) - Number(leftLinked);
    }
    if (state.view === "focus" && state.sortHigh) {
      const leftDecision = decisionFor(left, now)[2];
      const rightDecision = decisionFor(right, now)[2];
      if (leftDecision !== rightDecision) return rightDecision - leftDecision;
    }
    return (left.dueAt ? Date.parse(left.dueAt) : Infinity) - (right.dueAt ? Date.parse(right.dueAt) : Infinity);
  });
  return result;
}

function renderTimeline(now) {
  const dueNotes = state.notes.filter((note) => note.state === "active" && note.dueAt && Date.parse(note.dueAt) >= now)
    .sort((left, right) => Date.parse(left.dueAt) - Date.parse(right.dueAt)).slice(0, 4);
  const container = $("#timeline");
  if (!dueNotes.length) {
    container.innerHTML = `<div class="timeline-empty">Нет назначенных возвращений.<br>Пусть мысли остаются свободными.</div>`;
    return;
  }
  container.innerHTML = dueNotes.map((note) => {
    const due = new Date(note.dueAt);
    const today = new Date(now).toDateString() === due.toDateString();
    const time = today ? due.toLocaleTimeString("ru-RU", { hour: "2-digit", minute: "2-digit" }) : due.toLocaleDateString("ru-RU", { day: "numeric", month: "short" });
    return `<div class="timeline-item"><span class="timeline-time">${time}</span><span class="timeline-marker"></span><div class="timeline-copy"><strong>${escapeHtml(note.title)}</strong><small>${escapeHtml(friendlyDue(note, now))}</small></div></div>`;
  }).join("");
}

function renderFocus(now) {
  const next = state.notes.filter((note) => note.state === "active" && note.dueAt)
    .sort((left, right) => decisionFor(right, now)[2] - decisionFor(left, now)[2] || Date.parse(left.dueAt) - Date.parse(right.dueAt))[0];
  const title = $("#next-title");
  const copy = $("#next-copy");
  const time = $("#next-time");
  if (!next) {
    title.textContent = "Пока тихо. Создай первый живой стикер.";
    copy.textContent = "MEMENTO подскажет, когда к нему стоит вернуться.";
    time.textContent = "—";
    return;
  }
  title.textContent = next.title;
  copy.textContent = next.body || "Система помнит контекст — тебе не нужно держать его в голове.";
  time.textContent = friendlyDue(next, now);
}

function render(now = Date.now()) {
  const config = viewConfig[state.view];
  $("#view-crumb").textContent = config.crumb;
  $("#board-title").textContent = config.title;
  $("#board-kicker").textContent = config.kicker;
  $("#page-subtitle").textContent = config.subtitle;
  $("#page-title").innerHTML = config.headline;
  const day = new Date(now).toLocaleDateString("ru-RU", { weekday: "long", day: "numeric", month: "long" }).toLocaleUpperCase("ru-RU");
  $("#today-label").textContent = `СЕГОДНЯ · ${day}`;
  const active = state.notes.filter((note) => note.state === "active");
  const waiting = state.notes.filter((note) => note.state === "waiting" || note.state === "blocked");
  const done = state.notes.filter((note) => note.state === "done");
  const inbox = state.notes.filter((note) => note.state === "inbox");
  $("#focus-count").textContent = String(active.length);
  $("#inbox-count").textContent = String(inbox.length);
  $("#waiting-count").textContent = String(waiting.length);
  $("#metric-active").textContent = String(active.length);
  $("#metric-waiting").textContent = String(waiting.length);
  $("#metric-done").textContent = String(done.length);
  const reframe = active.filter((note) => decisionFor(note, now)[0] === "friction").length;
  const urgent = active.filter((note) => ["overdue", "imminent"].includes(decisionFor(note, now)[0])).length;
  const attention = urgent + reframe;
  $("#metric-attention").textContent = reframe ? `${reframe} пересобрать` : urgent ? `${urgent} сигнала` : "спокойно";
  $("#metric-attention-sub").textContent = reframe ? "изменить шаг вместо повтора" : urgent ? "система собрала моменты возврата" : "ничего не требует реакции";
  $("#radar-status").textContent = reframe ? "Есть задачи, которым нужен другой подход" : urgent ? "Есть что вернуть в фокус" : "Система спокойна";
  $("#radar-detail").textContent = reframe ? `${reframe} карточки несколько раз переносились. Система предлагает пересобрать следующий шаг.` : urgent ? `${urgent} карточки приближаются к моменту возвращения.` : "MEMENTO собирает сигналы и ждёт завершения зависимостей.";
  $("#attention-fill").style.width = `${Math.min(92, 14 + attention * 18 + waiting.length * 4)}%`;
  $("#attention-level").textContent = attention > 2 ? "Средняя" : attention ? "Умеренная" : "Низкая";
  $("#notification-label").textContent = state.preferences.notificationsEnabled ? "Напоминания включены" : "Включить напоминания";
  $("#quiet-enabled").checked = Boolean(state.preferences.quietHours.enabled);
  $("#quiet-start").value = state.preferences.quietHours.start;
  $("#quiet-end").value = state.preferences.quietHours.end;
  $("#digest-enabled").checked = Boolean(state.preferences.digestEnabled);
  renderFocus(now);
  renderTimeline(now);
  const visible = visibleNotes(now);
  $("#note-grid").classList.toggle("list-layout", state.layout === "list");
  $("#note-grid").innerHTML = visible.map((note) => renderCard(note, now)).join("");
  $("#empty-state").classList.toggle("hidden", visible.length !== 0);
  $("#note-grid").classList.toggle("hidden", visible.length === 0);
  $$(".nav-item").forEach((button) => button.classList.toggle("is-active", button.dataset.view === state.view));
  updateRelationOptions();
}

function notify(message) {
  const toast = $("#toast");
  toast.textContent = message;
  toast.classList.add("is-visible");
  clearTimeout(state.toastTimer);
  state.toastTimer = setTimeout(() => toast.classList.remove("is-visible"), 2600);
}

function openEditor(note = null, dependencySeed = "") {
  const form = $("#note-form");
  form.reset();
  const seededIds = typeof dependencySeed === "string" && dependencySeed ? [dependencySeed] : Array.isArray(dependencySeed) ? dependencySeed : [];
  const selectedDependencies = note ? dependencyIds(note) : seededIds;
  $("#note-id").value = note?.id ?? "";
  $("#editor-title").textContent = note ? "Изменить живой стикер" : "Создать живой стикер";
  $("#note-title").value = note?.title ?? "";
  $("#note-body").value = note?.body ?? "";
  $("#note-state").value = note?.state === "blocked" ? "active" : note?.state ?? "active";
  $("#note-kind").value = note?.kind ?? "action";
  $("#note-repeat").value = note?.repeat ?? "none";
  $("#note-first-step").value = note?.microStep ?? "";
  $("#note-priority").value = String(note?.priority ?? 60);
  $("#note-color").value = note?.color ?? "butter";
  $("#note-due").value = localDateTimeValue(note?.dueAt ?? "");
  $("#note-waiting").value = note?.waitingFor ?? "";
  updateRelationOptions(note?.id ?? "", selectedDependencies);
  $("#reframe-hint").classList.toggle("hidden", !(note && (note.snoozeCount ?? 0) >= 3));
  toggleWaitingField();
  $("#editor").showModal();
  requestAnimationFrame(() => $("#note-title").focus());
}

function updateRelationOptions(excludeId = $("#note-id")?.value ?? "", selectedIds = null) {
  const select = $("#note-after");
  if (!select) return;
  const selected = new Set(selectedIds ?? [...select.selectedOptions].map((option) => option.value));
  const options = state.notes.filter((note) => note.id !== excludeId && note.state !== "done");
  select.innerHTML = options.map((note) => `<option value="${escapeHtml(note.id)}">${escapeHtml(note.title)}</option>`).join("");
  [...select.options].forEach((option) => { option.selected = selected.has(option.value); });
}

function toggleWaitingField() {
  $("#waiting-field").classList.toggle("hidden", $("#note-state").value !== "waiting");
}

function saveNoteFromForm(event) {
  event.preventDefault();
  const id = $("#note-id").value || makeId();
  const previous = state.notes.find((note) => note.id === id);
  const dependsOnIds = [...$("#note-after").selectedOptions].map((option) => option.value);
  if (dependsOnIds.length > 12) {
    notify("У одного стикера может быть не больше двенадцати предварительных связей.");
    return;
  }
  if (wouldCreateDependencyCycle(id, dependsOnIds, state.notes)) {
    notify("Эта связь создаст цикл. Убери зависимость, которая ведёт обратно к текущему стикеру.");
    return;
  }
  const title = $("#note-title").value.trim();
  if (!title) {
    notify("Добавь короткое название — стикеру нужно имя.");
    return;
  }
  const microStep = $("#note-first-step").value.trim();
  const dependenciesResolved = dependsOnIds.every((dependencyId) => state.notes.find((item) => item.id === dependencyId)?.state === "done");
  let nextState = $("#note-state").value;
  if (dependsOnIds.length && !dependenciesResolved) nextState = "blocked";
  const note = {
    id,
    title,
    body: $("#note-body").value.trim(),
    kind: $("#note-kind").value,
    state: nextState,
    dueAt: fromLocalDateTime($("#note-due").value),
    priority: Number($("#note-priority").value),
    snoozeCount: microStep && microStep !== (previous?.microStep ?? "") ? 0 : (previous?.snoozeCount ?? 0),
    color: $("#note-color").value,
    waitingFor: $("#note-waiting").value.trim(),
    dependsOnIds,
    repeat: $("#note-repeat").value,
    microStep,
    events: previous?.events ?? [],
    createdAt: previous?.createdAt ?? Date.now(),
    lastNotifiedAt: previous?.lastNotifiedAt ?? null,
    recurrenceRootId: previous?.recurrenceRootId ?? null,
    completionCount: previous?.completionCount ?? 0,
  };
  if (note.state === "blocked" && !note.waitingFor) note.waitingFor = "Связанные стикеры";
  if (note.state !== "blocked" && note.waitingFor === "Связанные стикеры") note.waitingFor = "";
  if (previous) appendEvent(note, microStep !== (previous.microStep ?? "") ? "reframed" : "edited");
  else appendEvent(note, "created");
  const previousNotes = state.notes.slice();
  const existing = state.notes.findIndex((item) => item.id === id);
  if (existing >= 0) state.notes[existing] = note;
  else state.notes.unshift(note);
  if (!saveWorkspace()) {
    state.notes = previousNotes;
    render();
    return;
  }
  $("#editor").close();
  render();
  notify(note.state === "blocked" ? "Стикер сохранён. Он проснётся, когда будут завершены все связанные дела." : previous ? "Стикер обновлён." : "Мысль закреплена. Теперь у неё есть свой ритм.");
}

function nextOccurrence(note, completedAt) {
  if (note.repeat === "none") return null;
  const stepDays = note.repeat === "daily" ? 1 : 7;
  const scheduled = note.dueAt ? Date.parse(note.dueAt) : NaN;
  const base = new Date(Number.isFinite(scheduled) && scheduled > completedAt ? scheduled : completedAt);
  base.setDate(base.getDate() + stepDays);
  return {
    ...note,
    id: makeId(),
    state: dependenciesComplete(note, state.notes) ? "active" : "blocked",
    dueAt: base.toISOString(),
    snoozeCount: 0,
    lastNotifiedAt: null,
    completedAt: undefined,
    dependsOnIds: dependencyIds(note),
    waitingFor: dependenciesComplete(note, state.notes) ? "" : "Связанные стикеры",
    createdAt: completedAt,
    activatedAt: undefined,
    recurrenceRootId: note.recurrenceRootId ?? note.id,
    completionCount: 0,
    events: [{ type: "recurrence", details: `Следующий цикл после ${note.title}`, at: completedAt }],
  };
}

function wakeDueWaitingNotes(now = Date.now()) {
  let awakened = 0;
  for (const note of state.notes) {
    if (note.state !== "waiting" || !note.dueAt) continue;
    const decision = decisionFor(note, now);
    if (decision[1] !== "follow_up_due") continue;
    const reason = note.waitingFor;
    note.state = "active";
    note.waitingFor = "";
    note.snoozeCount = 0;
    note.activatedAt = now;
    appendEvent(note, "follow_up_due", reason ? `Контрольный возврат: ${reason}` : "Наступил срок проверки ожидания");
    awakened += 1;
  }
  if (awakened) saveWorkspace();
  return awakened;
}

function completeNote(id) {
  const note = state.notes.find((item) => item.id === id);
  if (!note || note.state !== "active") return;
  const completedAt = Date.now();
  note.state = "done";
  note.completedAt = completedAt;
  note.completionCount = (note.completionCount ?? 0) + 1;
  appendEvent(note, "completed");

  let awakened = 0;
  for (const dependent of state.notes) {
    if (!dependencyIds(dependent).includes(id) || dependent.state !== "blocked") continue;
    if (!dependenciesComplete(dependent, state.notes)) continue;
    dependent.state = dependent.waitingFor && dependent.waitingFor !== "Связанные стикеры" ? "waiting" : "active";
    if (dependent.state === "active" && !dependent.dueAt) dependent.dueAt = plusMinutes(10);
    if (dependent.waitingFor === "Связанные стикеры") dependent.waitingFor = "";
    dependent.snoozeCount = 0;
    dependent.activatedAt = completedAt;
    appendEvent(dependent, "awakened", note.title);
    awakened += 1;
  }

  const recurring = nextOccurrence(note, completedAt);
  if (recurring) state.notes.unshift(recurring);
  if (!saveWorkspace()) { render(); return; }
  render();
  const pieces = [];
  if (awakened) pieces.push(`разблокировано ${awakened}`);
  if (recurring) pieces.push("создан следующий цикл");
  notify(pieces.length ? `Готово: ${pieces.join(", ")}.` : "Стикер завершён. Цикл закрыт.");
}

function snoozeNote(id, minutes = 15) {
  const note = state.notes.find((item) => item.id === id);
  if (!note || note.state !== "active") return;
  note.dueAt = plusMinutes(minutes);
  note.snoozeCount = Math.min(20, (note.snoozeCount ?? 0) + 1);
  note.lastNotifiedAt = null;
  appendEvent(note, "snoozed", `${minutes} минут`);
  if (!saveWorkspace()) { render(); return; }
  render();
  notify(note.snoozeCount >= 3 ? "Три переноса — сигнал уменьшить шаг, а не получать ещё одно напоминание." : `Возвращение перенесено на ${minutes} минут.`);
}

function setNoteState(id, nextState) {
  const note = state.notes.find((item) => item.id === id);
  if (!note) return;
  const canActivate = dependenciesComplete(note, state.notes);
  note.state = nextState === "active" && !canActivate ? "blocked" : nextState;
  if (note.state === "active" && !note.dueAt) note.dueAt = plusMinutes(10);
  if (note.state === "active") {
    note.snoozeCount = 0;
    note.waitingFor = "";
    appendEvent(note, "reopened");
  }
  if (!saveWorkspace()) { render(); return; }
  render();
  notify(note.state === "blocked" ? "Сначала заверши все связанные стикеры." : nextState === "active" ? "Стикер снова в работе." : "Состояние стикера изменено.");
}

function handleCardAction(event) {
  const button = event.target.closest("[data-action]");
  if (!button) return;
  const { action, id } = button.dataset;
  const note = state.notes.find((item) => item.id === id);
  if (!note) return;
  if (action === "edit") openEditor(note);
  if (action === "complete") completeNote(id);
  if (action === "snooze") snoozeNote(id);
  if (action === "resume" || action === "reopen") setNoteState(id, "active");
  if (action === "reframe") {
    openEditor(note);
    $("#reframe-hint").classList.remove("hidden");
    requestAnimationFrame(() => $("#note-first-step").focus());
  }
}

function exportWorkspace() {
  const payload = JSON.stringify({
    schema: WORKSPACE_SCHEMA,
    exportedAt: new Date().toISOString(),
    appVersion: APP_VERSION,
    notes: state.notes,
    preferences: state.preferences,
  }, null, 2);
  const url = URL.createObjectURL(new Blob([payload], { type: "application/json" }));
  const anchor = document.createElement("a");
  anchor.href = url;
  anchor.download = `memento-backup-${new Date().toISOString().slice(0, 10)}.json`;
  anchor.click();
  URL.revokeObjectURL(url);
  notify("Резервная копия подготовлена.");
}

async function importWorkspace(file) {
  try {
    const data = JSON.parse(await file.text());
    if (file.size > MAX_WORKSPACE_BYTES) throw new Error("Резервная копия превышает лимит 5 МБ.");
    if ((!LEGACY_SCHEMAS.has(data.schema) && data.schema !== WORKSPACE_SCHEMA) || !Array.isArray(data.notes)) {
      throw new Error("Файл не соответствует поддерживаемой схеме резервной копии MEMENTO.");
    }
    if (data.notes.length > MAX_WORKSPACE_NOTES) throw new Error("В резервной копии больше 2 000 стикеров.");
    const importedNotes = prepareWorkspaceNotes(data.notes, { strict: true });
    const previousNotes = state.notes;
    const previousPreferences = state.preferences;
    state.notes = importedNotes;
    state.preferences = normalizePreferences(data.preferences);
    if (!saveWorkspace()) {
      state.notes = previousNotes;
      state.preferences = previousPreferences;
      render();
      return;
    }
    render();
    notify("Резервная копия восстановлена.");
  } catch (error) {
    notify(`Импорт не выполнен: ${error.message}`);
  }
}

async function enableNotifications() {
  if (!("Notification" in window)) {
    notify("Этот браузер не поддерживает системные уведомления.");
    return;
  }
  const permission = Notification.permission === "default" ? await Notification.requestPermission() : Notification.permission;
  if (permission !== "granted") {
    notify(permission === "denied" ? "Разрешение отклонено в настройках браузера." : "Разрешение не выдано.");
    return;
  }
  const previous = state.preferences.notificationsEnabled;
  state.preferences.notificationsEnabled = !previous;
  if (!saveWorkspace()) {
    state.preferences.notificationsEnabled = previous;
    render();
    return;
  }
  render();
  notify(state.preferences.notificationsEnabled ? "Напоминания включены. MEMENTO будет собирать сигналы." : "Системные напоминания отключены.");
  checkNotifications();
}

async function checkNotifications() {
  const now = Date.now();
  const awakened = wakeDueWaitingNotes(now);
  if (awakened) render(now);
  if (state.notificationCheckInFlight || !state.preferences.notificationsEnabled || !state.preferences.digestEnabled || !("Notification" in window) || Notification.permission !== "granted") return;
  const digest = buildNotificationDigest(state.notes, now, state.preferences);
  if (digest.status !== "ready") return;
  const names = digest.items.map((item) => item.title);
  const suffix = digest.remaining ? ` и ещё ${digest.remaining}` : "";
  const body = names.join(" · ") + suffix;
  state.notificationCheckInFlight = true;
  try {
    const options = {
      body,
      tag: "memento-attention-digest",
      renotify: false,
      icon: "assets/memento-mark.svg",
      badge: "assets/memento-mark.svg",
      data: { url: "./" },
    };
    if ("serviceWorker" in navigator && window.isSecureContext) {
      const registration = await navigator.serviceWorker.ready;
      await registration.showNotification("MEMENTO · время вернуться", options);
    } else {
      const notification = new Notification("MEMENTO · время вернуться", options);
      notification.onclick = () => { window.focus(); notification.close(); };
    }
    for (const item of digest.items) {
      const note = state.notes.find((candidate) => candidate.id === item.id);
      if (note) note.lastNotifiedAt = now;
    }
    state.preferences.lastDigestAt = now;
    saveWorkspace();
  } catch (error) {
    console.warn("MEMENTO could not display a system notification:", error);
    notify(`Наступил момент возвращения: ${body}`);
  } finally {
    state.notificationCheckInFlight = false;
  }
}

function setView(view) {
  if (!viewConfig[view]) return;
  state.view = view;
  render();
}

function bindEvents() {
  $("#new-note").addEventListener("click", () => openEditor());
  $("#new-note-top").addEventListener("click", () => openEditor());
  $("#empty-create").addEventListener("click", () => openEditor());
  $("#tip-create").addEventListener("click", () => openEditor(null, state.notes.find((note) => note.state === "active")?.id ?? ""));
  $("#note-form").addEventListener("submit", saveNoteFromForm);
  $("#note-grid").addEventListener("click", handleCardAction);
  $("#close-editor").addEventListener("click", () => $("#editor").close());
  $("#cancel-editor").addEventListener("click", () => $("#editor").close());
  $("#note-state").addEventListener("change", toggleWaitingField);
  $("#primary-nav").addEventListener("click", (event) => {
    const button = event.target.closest("[data-view]");
    if (button) setView(button.dataset.view);
  });
  $("#search").addEventListener("input", (event) => { state.query = event.target.value; render(); });
  $$("[data-layout]").forEach((button) => button.addEventListener("click", () => {
    state.layout = button.dataset.layout;
    $$("[data-layout]").forEach((item) => item.classList.toggle("is-selected", item === button));
    render();
  }));
  $("#sort-notes").addEventListener("click", () => { state.sortHigh = !state.sortHigh; $("#sort-notes").innerHTML = state.sortHigh ? "Сначала важное <span>⌄</span>" : "Сначала ближайшее <span>⌄</span>"; render(); });
  $("#theme-toggle").addEventListener("click", () => {
    const next = document.documentElement.dataset.theme === "dark" ? "light" : "dark";
    document.documentElement.dataset.theme = next;
    localStorage.setItem("memento.theme", next);
  });
  $("#notification-toggle").addEventListener("click", enableNotifications);
  $("#export-data").addEventListener("click", exportWorkspace);
  $("#import-data").addEventListener("click", () => $("#import-file").click());
  $("#backup-link").addEventListener("click", exportWorkspace);
  $("#import-file").addEventListener("change", (event) => { if (event.target.files?.[0]) importWorkspace(event.target.files[0]); });
  $("#quiet-enabled").addEventListener("change", (event) => { state.preferences.quietHours.enabled = event.target.checked; saveWorkspace(); render(); });
  $("#quiet-start").addEventListener("change", (event) => { state.preferences.quietHours.start = event.target.value; saveWorkspace(); });
  $("#quiet-end").addEventListener("change", (event) => { state.preferences.quietHours.end = event.target.value; saveWorkspace(); });
  $("#digest-enabled").addEventListener("change", (event) => { state.preferences.digestEnabled = event.target.checked; saveWorkspace(); });
  document.addEventListener("keydown", (event) => {
    if ((event.metaKey || event.ctrlKey) && event.key.toLowerCase() === "k") { event.preventDefault(); $("#search").focus(); }
    if (!event.metaKey && !event.ctrlKey && event.key.toLowerCase() === "n" && !["INPUT", "TEXTAREA", "SELECT"].includes(document.activeElement.tagName)) { event.preventDefault(); openEditor(); }
    if (event.key === "Escape" && $("#editor").open) $("#editor").close();
  });
  window.addEventListener("focus", () => { checkNotifications(); render(); });
  document.addEventListener("visibilitychange", () => { if (document.visibilityState === "visible") { checkNotifications(); render(); } });
}

async function registerServiceWorker() {
  if (!("serviceWorker" in navigator) || location.protocol === "file:") return;
  try { await navigator.serviceWorker.register("./sw.js", { scope: "./" }); }
  catch (error) { console.warn("MEMENTO service worker registration failed:", error); }
}

function initialise() {
  const theme = localStorage.getItem("memento.theme");
  if (theme === "dark" || theme === "light") document.documentElement.dataset.theme = theme;
  loadWorkspace();
  wakeDueWaitingNotes();
  bindEvents();
  render();
  registerServiceWorker();
  checkNotifications();
  window.setInterval(() => { checkNotifications(); render(); }, 60_000);
  window.setTimeout(() => { if (!state.notes.length) openEditor(); }, 250);
}

initialise();
