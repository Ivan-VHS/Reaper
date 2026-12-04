const CACHE_NAME = "memento-static-v2";
const APP_SHELL = ["./", "./index.html", "./styles.css", "./styles-part-2.css", "./styles-part-3.css", "./styles-part-4.css", "./app.js", "./policy.js", "./manifest.webmanifest", "./assets/memento-mark.svg"];

self.addEventListener("install", (event) => {
  event.waitUntil(caches.open(CACHE_NAME).then((cache) => cache.addAll(APP_SHELL)).then(() => self.skipWaiting()));
});

self.addEventListener("activate", (event) => {
  event.waitUntil(caches.keys().then((keys) => Promise.all(keys.filter((key) => key !== CACHE_NAME).map((key) => caches.delete(key)))).then(() => self.clients.claim()));
});

self.addEventListener("fetch", (event) => {
  if (event.request.method !== "GET" || new URL(event.request.url).origin !== self.location.origin) return;
  event.respondWith(caches.match(event.request).then((cached) => cached || fetch(event.request).then((response) => {
    if (response.ok && response.type === "basic") {
      const copy = response.clone();
      caches.open(CACHE_NAME).then((cache) => cache.put(event.request, copy));
    }
    return response;
  }).catch(() => caches.match("./index.html"))));
});

self.addEventListener("push", (event) => {
  let payload = { title: "MEMENTO · время вернуться", body: "У одного из стикеров наступил момент возвращения." };
  try { if (event.data) payload = { ...payload, ...event.data.json() }; } catch { /* Keep the safe default notification. */ }
  event.waitUntil(self.registration.showNotification(payload.title, {
    body: payload.body,
    icon: "./assets/memento-mark.svg",
    badge: "./assets/memento-mark.svg",
    tag: payload.tag || "memento-attention",
    data: { url: payload.url || "./" },
  }));
});

self.addEventListener("notificationclick", (event) => {
  event.notification.close();
  const requested = new URL(event.notification.data?.url || "./", self.location.origin);
  const target = requested.origin === self.location.origin ? requested.href : self.location.href;
  event.waitUntil(self.clients.matchAll({ type: "window", includeUncontrolled: true }).then((clients) => {
    const match = clients.find((client) => client.url.startsWith(self.location.origin));
    return match ? match.focus() : self.clients.openWindow(target);
  }));
});
