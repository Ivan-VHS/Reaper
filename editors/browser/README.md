# Reaper Syntax — Ghost & Cable (browser extension)

A local-only Manifest V3 content-script extension for Chromium browsers and Firefox. It colorizes explicitly labeled Reaper code blocks, `.rpr` file views, and high-confidence Reaper snippets on pages that render code in `<pre>`/`<code>` elements. It does not send page content anywhere and does not execute code samples.

## Install in Chromium browsers

1. Open `chrome://extensions` (or `edge://extensions` / `opera://extensions`).
2. Enable Developer mode.
3. Choose **Load unpacked** and select this `editors/browser` directory.
4. Allow the extension to run on the sites where Reaper snippets should be highlighted.

## Install in Firefox

Open `about:debugging#/runtime/this-firefox`, choose **Load Temporary Add-on...**, and select `manifest.json`. A temporary installation is removed when Firefox restarts; signed distribution is a separate release task.

## Scope and privacy

The manifest requests page access on all URLs so code blocks can be recognized without a per-site allowlist. Processing is local in the tab; there are no network requests, remote scripts, analytics, background worker or storage. Users who do not want broad page access should limit site access in browser extension settings. Browser stores require their own review and publication; this repository change does not publish the extension.

The extension only changes syntax presentation. It cannot recolor native application windows, PDFs rendered outside HTML text nodes, screenshots, images, canvas editors or code rendered inside inaccessible cross-origin frames.
