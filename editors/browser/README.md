# Reaper syntax — MORA browser adapter

A local-only Manifest V3 extension for Chromium browsers and Firefox. It highlights explicitly labelled Reaper/MOST code and high-confidence Reaper examples on GitHub, Gists, GitLab, Bitbucket, Codeberg and SourceHut. Colours use the same Reaper Spectrum roles as Reaper Studio and the editor adapters.

## Install (developer mode)

**Chromium / Edge / Opera:** open the browser's extensions page, enable Developer mode, choose **Load unpacked**, and select this directory.

**Firefox:** open `about:debugging#/runtime/this-firefox`, choose **Load Temporary Add-on…**, and select `manifest.json`. Temporary Firefox installs are removed when the browser restarts; signing and store publication are separate release steps.

## Access and privacy

The checked-in manifest is limited to the listed code-hosting sites. The content script processes visible HTML code blocks locally; it does not upload source, make network requests, use telemetry, or execute highlighted snippets. Users may further narrow site access in browser settings.

The extension cannot recolor arbitrary native application windows, local files outside browser content, PDF canvases, screenshots, image-only code, inaccessible cross-origin frames or terminal emulators. Extending the site allowlist requires an explicit manifest change and review.
