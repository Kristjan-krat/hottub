// SW build 20250825005741
const CACHE_NAME = "hp-cache-20250825005741";
const ASSETS = ["/","/index.html","/styles.css","/app.js","/logo-krat.png","/manifest.webmanifest"];

self.addEventListener("install", (event) => {
  self.skipWaiting();
  event.waitUntil(caches.open(CACHE_NAME).then((c)=>c.addAll(ASSETS)));
});
self.addEventListener("activate", (event) => {
  event.waitUntil((async ()=>{
    const keys = await caches.keys();
    await Promise.all(keys.map(k => k===CACHE_NAME ? null : caches.delete(k)));
    await self.clients.claim();
  })());
});
self.addEventListener("fetch", (event) => {
  const req = event.request;
  const url = new URL(req.url);
  if (req.method !== "GET" || url.origin !== location.origin) return;

  if (req.headers.get("accept")?.includes("text/html")) {
    event.respondWith((async ()=>{ try{ return await fetch(req); } catch{ return caches.match("/index.html"); } })());
    return;
  }
  event.respondWith((async ()=>{
    const cached = await caches.match(req);
    if (cached) return cached;
    const res = await fetch(req);
    const cache = await caches.open(CACHE_NAME);
    cache.put(req, res.clone());
    return res;
  })());
});
