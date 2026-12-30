import assert from "node:assert/strict";
import { createServer } from "node:http";
import { readFile, stat } from "node:fs/promises";
import { extname, resolve, sep, dirname } from "node:path";
import { fileURLToPath } from "node:url";
import { chromium, firefox, webkit } from "playwright";

const repositoryRoot = resolve(dirname(fileURLToPath(import.meta.url)), "../../..");
const packageRoot = resolve(process.env.REAPER_WEB_PACKAGE_DIR || resolve(repositoryRoot, "build", "web"));
const mimeTypes = new Map([
  [".html", "text/html; charset=utf-8"],
  [".js", "text/javascript; charset=utf-8"],
  [".css", "text/css; charset=utf-8"],
  [".json", "application/json; charset=utf-8"],
  [".wasm", "application/wasm"]
]);

const manifestPath = resolve(packageRoot, "reaper_web_package.v1.json");
const packageManifest = JSON.parse(await readFile(manifestPath, "utf-8"));
const planPath = resolve(packageRoot, packageManifest.render_plan.path);
const plan = JSON.parse(await readFile(planPath, "utf-8"));
assert.equal(packageManifest.schema, "reaper.web.package.v1", "browser package manifest is versioned");
assert.equal(packageManifest.render_plan_schema, "reaper.web.render-plan.v2",
  "package manifest identifies the v2 action plan");
assert.equal(packageManifest.render_plan.schema, plan[0], "plan entry and package schema agree");
assert.equal(plan[0], "reaper.web.render-plan.v2", "browser plan uses the typed action schema");
assert.equal(plan[1], "browser.conformance", "browser plan came from the Reaper conformance source");
assert.equal(packageManifest.render_plan.application_id, plan[1], "manifest identifies the Reaper application");
assert.equal(packageManifest.wasm.abi, "reaper.web.wasm/1", "WASM artifact declares its ABI");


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
    await page.addInitScript(() => {
      window.reaperEvents = [];
      window.reaperHandlerResults = [];
      window.addEventListener("reaper:action", event => window.reaperEvents.push(event.detail));
      window.addEventListener("reaper:handler-result", event =>
        window.reaperHandlerResults.push(event.detail));
    });
    await page.goto(baseUrl, { waitUntil: "load" });
    await page.waitForFunction(() => Boolean(window.ReaperApp && window.ReaperApp.root),
      null, { timeout: 15000 });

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

    const typography = await page.locator("[data-rpr-node=title]").evaluate(element => {
      const style = getComputedStyle(element);
      return { fontFamily: style.fontFamily, lineHeight: style.lineHeight };
    });
    assert.match(typography.fontFamily, /Inter/ , name + ": Reaper font-family token reaches browser CSS");
    assert.equal(typography.lineHeight, "19.2px", name + ": Reaper line-height reaches browser CSS");
    const wrapMode = await page.locator("[data-rpr-node=main-row]")
      .evaluate(element => getComputedStyle(element).flexWrap);
    assert.equal(wrapMode, "wrap", name + ": Reaper flex-wrap token reaches browser CSS");
    const gridGaps = await page.locator("[data-rpr-node=tile-grid]").evaluate(element => {
      const style = getComputedStyle(element);
      return [style.columnGap, style.rowGap];
    });
    assert.deepEqual(gridGaps, ["16px", "12px"], name + ": Reaper grid gaps reach browser CSS");

    await page.getByRole("button", { name: "Run action" }).click();
    assert.equal(
      await page.locator("[data-rpr-node=counter]").inputValue(),
      "1",
      name + ": Reaper action increments its numeric signal"
    );
    await page.getByRole("textbox", { name: "Search" }).fill("reaper compiler");
    const dispatched = await page.evaluate(() => window.reaperEvents);
    assert.deepEqual(dispatched.map(event => event.handler), ["run_action", "search_changed"],
      name + ": event handlers dispatch to Reaper symbols");
    assert.equal(dispatched[0].kind, "click");
    assert.equal(dispatched[1].payload.value, "reaper compiler");

    const handlerResults = await page.evaluate(() => window.reaperHandlerResults);
    assert.deepEqual(handlerResults.map(item => item.handler), ["run_action", "search_changed"],
      name + ": Reaper craft handlers execute in the WASM runtime");
    assert.ok(handlerResults.every(item => /^-?\d+$/.test(item.result)),
      name + ": WASM handler results cross the generated host ABI as integer values");
    assert.ok(handlerResults.every(item => item.result !== "-9223372036854775808"),
      name + ": event names resolve to executable Reaper functions, not the missing-handler sentinel");

    assert.equal(await page.locator("#search").count(), 0, name + ": node ids stay data-bound");
    assert.equal(await page.locator("[data-rpr-node=search]").inputValue(), "reaper compiler",
      name + ": Reaper input action writes the event value back into the signal");
    const wrongTypeSignalUpdate = await page.evaluate(() => window.ReaperApp.setSignal("query", 42));
    assert.equal(wrongTypeSignalUpdate, false, name + ": signal API rejects a value with the wrong type");
    const signalUpdated = await page.evaluate(() => window.ReaperApp.setSignal("query", "updated"));
    assert.equal(signalUpdated, true);
    assert.equal(await page.locator("[data-rpr-node=search]").inputValue(), "updated",
      name + ": signal updates reconcile a bound property");

    await page.waitForFunction(() =>
      document.querySelector("[data-rpr-node=app]")?.dataset.rprViewport === "compact");
    const compactDirection = await page.locator("[data-rpr-node=main-row]")
      .evaluate(element => getComputedStyle(element).flexDirection);
    assert.equal(compactDirection, "column", name + ": compact layout stacks rows");
    const compactGridColumns = await page.locator("[data-rpr-node=tile-grid]")
      .evaluate(element => getComputedStyle(element).gridTemplateColumns.trim().split(/\s+/).length);
    assert.equal(compactGridColumns, 1, name + ": compact grid collapses to one column");

    await page.setViewportSize({ width: 1280, height: 900 });
    await page.waitForFunction(() =>
      document.querySelector("[data-rpr-node=app]")?.dataset.rprViewport === "wide");
    const wideDirection = await page.locator("[data-rpr-node=main-row]")
      .evaluate(element => getComputedStyle(element).flexDirection);
    assert.equal(wideDirection, "row", name + ": wide layout restores horizontal rows");
    const wideGridColumns = await page.locator("[data-rpr-node=tile-grid]")
      .evaluate(element => getComputedStyle(element).gridTemplateColumns.trim().split(/\s+/).length);
    assert.equal(wideGridColumns, 2, name + ": wide grid restores two columns");

    await page.getByRole("link", { name: "Open details" }).click();
    assert.equal(await page.locator("[data-rpr-node=detail-screen]").isVisible(), true,
      name + ": anchor navigation displays its route target");
    assert.equal(await page.locator("[data-rpr-node=main-view]").isVisible(), false,
      name + ": anchor navigation hides the previous route view");
    assert.equal(await page.locator("[data-rpr-node=app]").isVisible(), true,
      name + ": root application shell remains mounted");
    await page.goBack();
    await page.waitForFunction(() =>
      document.querySelector("[data-rpr-node=main-view]")?.hidden === false);
    assert.equal(await page.locator("[data-rpr-node=detail-screen]").isVisible(), false,
      name + ": history navigation restores the previous route");
    const navigation = await page.evaluate(() => window.ReaperApp.navigate("/details"));
    assert.equal(navigation, true);
    assert.equal(await page.locator("[data-rpr-node=detail-screen]").isVisible(), true,
      name + ": programmatic route switching displays the target");
    assert.equal(await page.locator("[data-rpr-node=app]").isVisible(), true,
      name + ": programmatic routing preserves the root shell");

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

    const unsafeActionPlan = structuredClone(plan);
    unsafeActionPlan[6][0][2] = [["eval", "window.reaperInjected = true"]];
    const invalidActionMount = await page.evaluate(renderPlan => {
      const target = document.createElement("div");
      try {
        window.ReaperWeb.mount(target, renderPlan, { dispatch: () => {} });
        return { rejected: false, childCount: target.childElementCount };
      } catch (error) {
        return { rejected: true, childCount: target.childElementCount };
      }
    }, unsafeActionPlan);
    assert.equal(invalidActionMount.rejected, true, name + ": unknown action opcodes are rejected");
    assert.equal(invalidActionMount.childCount, 0, name + ": invalid action table cannot partially mount");

    const wasm = await page.evaluate(async expectedSha256 => {
      const runtime = await window.ReaperWeb.loadWasm("./reaper_web_plan.wasm", {}, expectedSha256);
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
    }, packageManifest.wasm.sha256);
    assert.equal(wasm.abiVersion, 1, name + ": WebAssembly ABI version");
    assert.equal(wasm.layoutCount, 48, name + ": exported C memory layout table");
    assert.equal(wasm.smokeStatus, 0, name + ": WebAssembly backend executes its plan self-check");
    assert.equal(wasm.invalidPointerStatus, 1, name + ": invalid linear-memory offsets fail closed");

    await page.evaluate(() => window.ReaperApp.unmount());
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
    throw new Error("Missing reaper_web_plan.wasm in the generated Reaper browser package; build the CMake reaper-web-wasm target first.");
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
