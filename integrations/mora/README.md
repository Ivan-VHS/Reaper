# Reaper Studio — DAK Desktop registration

**Status:** specified, not activated.  
**Purpose:** optional registration metadata for the Reaper Studio developer application.

This directory describes a future DAK host-desktop registration. The manifest is not a launcher, installer or execution grant.

## Manifest contract

`manifest.json` follows the versioned DAK host-desktop application manifest. It currently points to the repository's legacy `reaper_desktop.py` entry point and Python 3 compatibility runtime. That legacy entry point is not the normative definition of Reaper semantics and is not a substitute for the native compiler/runtime roadmap.

The registration remains opt-in and inactive. The DAK browser reference preview cannot start native processes. The Qt 6 host-native shell can create top-level host windows, but does not execute manifest command strings; a trusted process broker and verified package lifecycle are not connected here.

## Local compatibility launch

From the Reaper repository root, the legacy entry point may be run directly for compatibility work:

~~~sh
python reaper_desktop.py
~~~

Use the repository's own trusted setup instructions. The language Semantic Core and conformance corpus remain authoritative regardless of this optional desktop-registration record.

## Security boundary

A future native launcher must validate the manifest, resolve the entry point beneath the trusted installed project root, select an approved runtime, pass arguments without shell interpolation and request operator approval. Registration must never trigger automatic installation or execution.

[Reaper project README](../../README.md) · [DAK repository](https://github.com/Ivan-VHS/DAK)
