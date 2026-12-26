import assert from "node:assert/strict";
import { createServer } from "node:http";
import { readFile, stat } from "node:fs/promises";
import { extname, resolve, sep } from "node:path";
import { chromium, firefox, webkit } from "playwright";

const packageRoot = resolve(
  process.env.REAPER_STUDIO_PACKAGE_DIR || "build/web-studio"
);
const manifest = JSON.parse(await readFile(
  resolve(packageRoot, "reaper_web_package.v1.json"), "utf-8"
));
const plan = JSON.parse(await readFile(
  resolve(packageRoot, manifest.render_plan.path), "utf-8"
));

assert.equal(manifest.schema, "reaper.web.package.v1");
assert.equal(plan[0], "reaper.web.render-plan.v1");
assert.equal(plan[1], "reaper.studio.workbench.2027");
assert.equal(manifest.render_plan.application_id, plan[1]);
assert.equal(manifest.render_plan.native_aot, false);
assert.equal(manifest.wasm.abi, "reaper.web.wasm/1");

const mimeTypes = new Map([
  [".html", "text/html; charset=utf-8"],
  [".js", "text/javascript; charset=utf-8"],
  [".css", "text/css; charset=utf-8"],
  [".json", "application/json; charset=utf-8"],
  [".wasm", "application/wasm"]
]);

async function servePackage() {
  const server = createServer(async (request, response) => {
    try {
      const pathname = decodeURIComponent(
        new URL(request.url || "/", "http://127.0.0.1").pathname
      );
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
  return {
    url: "http://127.0.0.1:" + server.address().port + "/",
    close: () => new Promise((resolveClose, reject) =>
      server.close(error => error ? reject(error) : resolveClose()))
  };
}

async function runStudioBrowser(name, browserType, url) {
  const browser = await browserType.launch({ headless: true });
  try {
    const page = await browser.newPage({ viewport: { width: 1600, height: 900 } });
    await page.addInitScript(() => {
      window.reaperActions = [];
      window.addEventListener("reaper:action", event => {
        window.reaperActions.push(event.detail);
      });
    });
    await page.goto(url, { waitUntil: "load" });
    await page.waitForFunction(() => Boolean(window.ReaperApp && window.ReaperApp.root));

    await page.getByRole("heading", { name: "REAPER STUDIO" }).waitFor({ state: "visible" });
    await page.locator('[data-rpr-node="project-explorer"]').waitFor({ state: "visible" });
    await page.locator('[data-rpr-node="source-editor"]').waitFor({ state: "visible" });
    await page.locator('[data-rpr-node="type-inspector"]').waitFor({ state: "visible" });
    await page.locator('[data-rpr-node="output-console"]').waitFor({ state: "visible" });

    for (const requiredText of [
      "main.rpr",
      "src/web_frontend.c",
      "src/web_render_plan.c",
      "reaper/parser.py",
      "reaper/runtime.py",
      "reaper_web_host.js",
      "reaper_web_host.css",
      "Diagnostics  ·  NOT EVALUATED",
      "Golden tests  ·  NOT RUN",
      "x86_64 / ELF  ·  UNVERIFIED"
    ]) {
      assert.equal(
        await page.getByText(requiredText, { exact: false }).count() > 0,
        true,
        name + ": visible workbench content " + requiredText
      );
    }

    const search = page.getByRole("searchbox", { name: "Search workspace" });
    await search.fill("frontend.rpr");
    await page.getByRole("button", { name: "Request workspace build" }).click();
    const actions = await page.evaluate(() => window.reaperActions);
    assert.deepEqual(
      actions.map(action => action.handler),
      ["studio_search_changed", "studio_build_requested"],
      name + ": UI dispatches stable Reaper handler symbols"
    );
    assert.equal(actions[0].kind, "input");
    assert.equal(actions[0].payload.value, "frontend.rpr");
    assert.equal(actions[1].kind, "click");

    const wasm = await page.evaluate(async expectedSha256 => {
      const runtime = await window.ReaperWeb.loadWasm(
        "./reaper_web_plan.wasm", {}, expectedSha256
      );
      return {
        abiVersion: runtime.abiVersion,
        smokeStatus: runtime.exports.reaper_web_wasm_plan_smoke()
      };
    }, manifest.wasm.sha256);
    assert.equal(wasm.abiVersion, 1, name + ": C17 WASM host ABI is present");
    assert.equal(wasm.smokeStatus, 0, name + ": C17 WASM host self-check passes");

    for (const viewport of [
      { width: 1600, height: 900 },
      { width: 1280, height: 720 },
      { width: 3840, height: 2160 },
      { width: 390, height: 844 }
    ]) {
      await page.setViewportSize(viewport);
      await page.waitForTimeout(40);
      const geometry = await page.evaluate(() => ({
        viewportWidth: window.innerWidth,
        documentWidth: document.documentElement.scrollWidth,
        viewport: document.querySelector("[data-rpr-node='reaper-studio-root']")?.dataset.rprViewport
      }));
      assert.equal(
        geometry.documentWidth <= geometry.viewportWidth,
        true,
        name + ": no horizontal overflow at " + viewport.width + "px"
      );
      if (viewport.width < 640) {
        assert.equal(geometry.viewport, "compact", name + ": compact layout activates below 640px");
      } else {
        assert.equal(geometry.viewport, "wide", name + ": wide layout activates at desktop widths");
      }
    }

    assert.equal(
      await page.locator('[data-rpr-node="pipeline-native"]').textContent(),
      "04  Native AOT / WASM  ·  UNVERIFIED",
      name + ": unsupported compiler maturity stays explicit"
    );
    await page.evaluate(() => window.ReaperApp.unmount());
    assert.equal(
      await page.locator("[data-reaper-app-root] > *").count(),
      0,
      name + ": workbench unmount releases the mounted subtree"
    );
  } finally {
    await browser.close();
  }
}

async function main() {
  const wasmPath = resolve(packageRoot, manifest.wasm.path);
  await stat(wasmPath);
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
        await runStudioBrowser(name, browserType, server.url);
        console.log(name + ": Reaper Studio workbench, action dispatch, WASM and responsive layout passed");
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
  console.log("Reaper Studio browser workbench passed in Chromium, Firefox and WebKit.");
}

await main();
