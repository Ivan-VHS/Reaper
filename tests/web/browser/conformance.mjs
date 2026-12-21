import assert from "node:assert/strict";
import { createServer } from "node:http";
import { readFile, stat } from "node:fs/promises";
import { extname, resolve, sep, dirname } from "node:path";
import { fileURLToPath } from "node:url";
import { chromium, firefox, webkit } from "playwright";

const repositoryRoot = resolve(dirname(fileURLToPath(import.meta.url)), "../../..");
const packageRoot = resolve(repositoryRoot, "build", "web");
const mimeTypes = new Map([
  [".html", "text/html; charset=utf-8"],
  [".js", "text/javascript; charset=utf-8"],
  [".css", "text/css; charset=utf-8"],
  [".json", "application/json; charset=utf-8"],
  [".wasm", "application/wasm"]
]);

const plan = [
  "reaper.web.render-plan.v1",
  "browser.conformance",
  [
    ["set_global_style", [["surface", "canvas"], ["ink", "text.primary"], ["padding", 16]]],
    ["create_node", "app", "screen"],
    ["set_style", "app", "layout", "flow"],
    ["create_node", "main-row", "row"],
    ["set_style", "main-row", "direction", "row"],
    ["set_style", "main-row", "gap", 12],
    ["create_node", "title", "heading"],
    ["set_property", "title", "text", "<script>window.reaperInjected = true</script>"],
    ["set_property", "title", "accessible_name", "Renderer safety test"],
    ["create_node", "run", "button"],
    ["set_property", "run", "label", "Run"],
    ["set_property", "run", "accessible_name", "Run action"],
    ["bind_event", "run", "click", "run_action"],
    ["create_node", "search", "input"],
    ["set_property", "search", "placeholder", "Search"],
    ["set_property", "search", "accessible_name", "Search"],
    ["bind_event", "search", "input", "search_changed"],
    ["create_node", "details-link", "link"],
    ["set_property", "details-link", "label", "Details"],
    ["set_property", "details-link", "url", "/details"],
    ["create_node", "detail-screen", "screen"],
    ["set_property", "detail-screen", "text", "Details panel"],
    ["append_child", "app", "main-row"],
    ["append_child", "main-row", "title"],
    ["append_child", "main-row", "run"],
    ["append_child", "main-row", "search"],
    ["append_child", "main-row", "details-link"],
    ["append_child", "app", "detail-screen"],
    ["bind_signal", "query", "search", "value"],
    ["register_route", "/", "app"],
    ["register_route", "/details", "detail-screen"]
  ],
  [["query", 0, "initial", [], []]],
  [["reaper.web.binding.v1", "query", "search", "value"]],
  [
    ["reaper.web.route.v1", "/", "app"],
    ["reaper.web.route.v1", "/details", "detail-screen"]
  ]
];

async function servePackage() {
  const server = createServer(async (request, response) => {
    try {
      const pathname = decodeURIComponent(new URL(request.url || "/", "http://127.0.0.1").pathname);
      const relative = pathname === "/" ? "index.html" : pathname.slice(1);
      const target = resolve(packageRoot, relative);
      if (target !== packageRoot && !target.startsWith(packageRoot + sep)) {
        response.writeHead(403).end("Forbidden");
        return;
      }
      const metadata = await stat(target);
      if (!metadata.isFile()) {
        response.writeHead(404).end("Not found");
        return;
      }
      const body = await readFile(target);
      response.writeHead(200, {
        "content-type": mimeTypes.get(extname(target)) || "application/octet-stream",
        "content-length": body.length,
        "cache-control": "no-store"
      });
      response.end(body);
    } catch {
      response.writeHead(404).end("Not found");
    }
  });
  await new Promise((resolveListen, reject) => {
    server.once("error", reject);
    server.listen(0, "127.0.0.1", resolveListen);
  });
  const address = server.address();
  return {
    url: "http://127.0.0.1:" + address.port + "/",
    close: () => new Promise((resolveClose, reject) =>
      server.close(error => error ? reject(error) : resolveClose()))
  };
}

async function runBrowser(name, browserType, baseUrl) {
  const browser = await browserType.launch({ headless: true });
  try {
    const page = await browser.newPage({ viewport: { width: 390, height: 844 } });
    await page.goto(baseUrl, { waitUntil: "load" });
    await page.evaluate(async renderPlan => {
      window.reaperEvents = [];
      window.reaperMount = window.ReaperWeb.mount(
        document.querySelector("[data-reaper-app-root]"),
        renderPlan,
        { dispatch: event => window.reaperEvents.push(event) }
      );
    }, plan);

    const heading = page.getByRole("heading", { name: "Renderer safety test" });
    await heading.waitFor({ state: "visible" });
    assert.equal(
      await heading.evaluate(element => element.textContent),
      "<script>window.reaperInjected = true</script>",
      name + ": text is rendered literally"
    );
    assert.equal(await page.evaluate(() => window.reaperInjected), undefined,
      name + ": text does not execute as script");
    assert.equal(await page.locator("[data-rpr-node=title] script").count(), 0,
      name + ": no markup injection occurred");

    await page.getByRole("button", { name: "Run action" }).click();
    await page.getByRole("textbox", { name: "Search" }).fill("reaper compiler");
    const dispatched = await page.evaluate(() => window.reaperEvents);
    assert.deepEqual(dispatched.map(event => event.handler), ["run_action", "search_changed"],
      name + ": event handlers dispatch to Reaper symbols");
    assert.equal(dispatched[0].kind, "click");
    assert.equal(dispatched[1].payload.value, "reaper compiler");

    assert.equal(await page.locator("#search").count(), 0, name + ": node ids stay data-bound");
    assert.equal(await page.locator("[data-rpr-node=search]").inputValue(), "initial",
      name + ": the signal's initial value is applied");
    const signalUpdated = await page.evaluate(() => window.reaperMount.setSignal("query", "updated"));
    assert.equal(signalUpdated, true);
    assert.equal(await page.locator("[data-rpr-node=search]").inputValue(), "updated",
      name + ": signal updates reconcile a bound property");

    await page.waitForFunction(() =>
      document.querySelector("[data-rpr-node=app]")?.dataset.rprViewport === "compact");
    const compactDirection = await page.locator("[data-rpr-node=main-row]")
      .evaluate(element => getComputedStyle(element).flexDirection);
    assert.equal(compactDirection, "column", name + ": compact layout stacks rows");

    await page.setViewportSize({ width: 1280, height: 900 });
    await page.waitForFunction(() =>
      document.querySelector("[data-rpr-node=app]")?.dataset.rprViewport === "wide");
    const wideDirection = await page.locator("[data-rpr-node=main-row]")
      .evaluate(element => getComputedStyle(element).flexDirection);
    assert.equal(wideDirection, "row", name + ": wide layout restores horizontal rows");

    const navigation = await page.evaluate(() => window.reaperMount.navigate("/details"));
    assert.equal(navigation, true);
    assert.equal(await page.locator("[data-rpr-node=detail-screen]").isVisible(), true,
      name + ": route targets become visible");
    assert.equal(await page.locator("[data-rpr-node=app]").isVisible(), true,
      name + ": root screen remains mounted");

    const unsafePlan = structuredClone(plan);
    const unsafeUrl = unsafePlan[2].find(instruction =>
      instruction[0] === "set_property" && instruction[1] === "details-link" && instruction[2] === "url");
    unsafeUrl[3] = "javascript:window.reaperInjected = true";
    const invalidMount = await page.evaluate(renderPlan => {
      const target = document.createElement("div");
      try {
        window.ReaperWeb.mount(target, renderPlan, { dispatch: () => {} });
        return { rejected: false, childCount: target.childElementCount };
      } catch (error) {
        return { rejected: true, message: error.message, childCount: target.childElementCount };
      }
    }, unsafePlan);
    assert.equal(invalidMount.rejected, true, name + ": unsafe URL is rejected");
    assert.equal(invalidMount.childCount, 0, name + ": failed validation does not partially mount DOM");

    const wasm = await page.evaluate(async () => {
      const runtime = await window.ReaperWeb.loadWasm("./reaper_web_plan.wasm");
      return {
        abiVersion: runtime.abiVersion,
        layoutCount: runtime.layout.length,
        smokeStatus: runtime.exports.reaper_web_wasm_plan_smoke(),
        invalidPointerStatus: runtime.buildPlan({
          document: 0,
          instructions: 0,
          instructionCapacity: 0,
          scratch: 0,
          scratchCapacity: 0,
          plan: 0,
          diagnostic: 0
        })
      };
    });
    assert.equal(wasm.abiVersion, 1, name + ": WebAssembly ABI version");
    assert.equal(wasm.layoutCount, 48, name + ": exported C memory layout table");
    assert.equal(wasm.smokeStatus, 0, name + ": WebAssembly backend executes its plan self-check");
    assert.equal(wasm.invalidPointerStatus, 1, name + ": invalid linear-memory offsets fail closed");

    await page.evaluate(() => window.reaperMount.unmount());
    assert.equal(await page.locator("[data-reaper-app-root] > *").count(), 0,
      name + ": unmount releases the DOM subtree");
  } finally {
    await browser.close();
  }
}

async function main() {
  const wasmPath = resolve(packageRoot, "reaper_web_plan.wasm");
  try {
    await stat(wasmPath);
  } catch {
    throw new Error("Missing build/web/reaper_web_plan.wasm; run tools/build_web_wasm.py first.");
  }
  const server = await servePackage();
  const browsers = [
    ["Chromium", chromium],
    ["Firefox", firefox],
    ["WebKit", webkit]
  ];
  const failures = [];
  try {
    for (const [name, browserType] of browsers) {
      try {
        await runBrowser(name, browserType, server.url);
        console.log(name + ": Reaper DOM, event, route, responsive and WASM conformance passed");
      } catch (error) {
        failures.push({ name, error });
        console.error(name + ": FAILED\n" + (error.stack || error));
      }
    }
  } finally {
    await server.close();
  }
  if (failures.length > 0) {
    process.exitCode = 1;
    return;
  }
  console.log("Reaper browser conformance passed in Chromium, Firefox and WebKit.");
}

await main();
