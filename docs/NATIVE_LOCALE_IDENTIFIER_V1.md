# Native Locale Identifier (NLI) v1

**Status:** implementation contract  
**Wire format:** BCP 47 language tags  
**Profile bound:** 255 ASCII bytes  
**Canonical internal name:** Native Locale Identifier (NLI)

## 1. Purpose

NLI is the platform-native language and locale identification layer used by Reaper and Pytyliki. It is not a replacement language-tag standard and does not introduce a project-specific wire format. Persisted identifiers remain interoperable BCP 47 tags.

The requested descriptive names — Indigenous Complete Linguistic Code; Aboriginal Entire Language Identifier; Autonomous Whole Language Tag; Innate Full Language Symbol; Inherent Total Language Designator; Intrinsic Comprehensive Language Token; Natural Inclusive Linguistic Identifier; Original Exhaustive Language Abbreviation; Local Absolute Language Notation; Domestic Perfect Language Marker; Homegrown Finished Language Descriptor; Autochthonous Finalized Language Label; Endemic Concluded Language Specification; Native-Born Accomplished Language Representation; Locally-Bred Fulfilled Linguistic Notation; Vernacular Unabridged Language Standard; Authentic Unrestricted Language Classification; Organic All-Encompassing Language Encoding; Built-In Thorough Locale Identifier; and Platform-Native Definitive ISO Language Tag — are descriptive title variants only. They are not alternate encodings, API names, or accepted wire-format tokens. The last phrase is corrected in technical use to “Platform-Native Definitive BCP 47 Language Tag”: a complete language tag is governed by BCP 47, not by a single ISO code system.

## 2. Standards boundary

- **BCP 47** defines the language-tag structure and its subtag registry model. RFC 5646 is the language-tag syntax document in BCP 47.
- ISO 639 language subtags, ISO 15924 script subtags, and ISO 3166 region subtags are sources for parts of the tag space; they do not define the complete tag grammar.
- **RFC 4647** defines language-tag matching. Matching and fallback are separate from parsing.
- **Unicode UTS #35 / CLDR** defines locale data and Unicode locale behavior, including the Unicode `u` and transformed-content `t` extensions. CLDR locale identifiers may use underscore separators in their own serialized form; NLI's public BCP 47 input uses hyphens.
- The baseline data reference for this contract is CLDR 49. The installed OS/ICU/CLDR provider may expose newer compatible locale data.

## 3. Tag structure

NLI accepts the BCP 47 language-tag grammar: primary language; optional extlang subtags; optional script; optional region; zero or more variants; zero or more singleton extensions with at least one extension subtag; optional private-use sequence. The parser also recognizes the grandfathered tags defined by BCP 47 and private-use-only tags beginning with `x-`.

Tags are ASCII alphanumeric subtags separated by hyphens. Underscores, empty subtags, non-ASCII bytes, subtags longer than eight characters, malformed extension sequences, repeated extension singletons, and repeated variants are rejected.

The implementation profile accepts tags up to 255 bytes, including extension-rich Unicode locale identifiers. It must support tags of at least 35 characters as required by BCP 47. A future profile may raise the 255-byte product bound without changing the wire format.

## 4. Parsing, well-formedness, validity, canonicalization

The native parser provides **syntax validation and presentation-casing normalization** only. Its success result means “well-formed according to the supported BCP 47 grammar”; it does not assert that every subtag is currently registered or that deprecated subtags have been replaced by their Preferred-Value aliases.

Presentation casing is deterministic: language, extlang, variant, extension, and private-use subtags are lowercase; script is title case; alphabetic region is uppercase. Tags are case-insensitive, so casing normalization does not change their identity.

Registry validation and semantic canonicalization are a separate, optional layer. They require a pinned, locally available IANA Language Subtag Registry snapshot and explicit alias policy. Do not perform hidden network requests, silently rewrite persisted user input, or describe syntax-only parser output as registry-validated.

Keep both values when needed:
- `requested_tag`: the user's exact persisted input;
- `normalized_tag`: the parser's casing-normalized form used for stable comparison and diagnostics.

`und` is a valid language subtag for undetermined language; it is not the same as a missing locale setting. `x-...` denotes private use and is never presented as a registered public language. Registry-sensitive claims require registry data.

## 5. Locale-data and fallback policy

Parsing does not perform formatting, translation, collation, plural selection, or direction inference. Those use the platform locale provider / compatible CLDR data.

Fallback order for catalog lookup:
1. exact normalized tag;
2. script parent when present;
3. language parent;
4. configured source locale.

Do not strip script information before script-parent lookup. Do not convert BCP 47 tags to CLDR underscore identifiers by ad-hoc string replacement; use an explicit standards-aware adapter. Do not mutate message IDs, protocol fields, serialized numbers, ABI names, or source code to localize them.

## 6. Project ownership

### Reaper

Reaper owns language-level locale metadata and diagnostics. The native C17 NLI parser is compiler-core infrastructure. The next integration point is validation of `@use ... locale=...` metadata and surfacing precise diagnostics from the language service. Parser presence alone does not claim that every Reaper frontend or editor path already consumes it.

### Pytyliki

Pytyliki owns the native C11 locale-tag parser used by its i18n/catalog and tooling contracts. It remains an engineering workstation; this work does not move locale formatting or translation into the real-time DSP path. Catalogs remain local, versioned, and explicitly selected. Existing English, Russian, Ukrainian, Simplified Chinese, and Arabic catalogs keep their current status.

## 7. Security and resource limits

The parser is deterministic, bounded, allocation-free, locale-independent, and offline. It reads no files, uses no network, and does not call host locale APIs. Input is bounded to 255 bytes and 128 subtags. Callers must not trust locale tags as paths, file names, language identity claims, or authorization signals.

## 8. Conformance vectors

Accepted and normalized:
- `EN-us` → `en-US`
- `sr-latn-rs` → `sr-Latn-RS`
- `zh-cmn-Hans-CN` → `zh-cmn-Hans-CN`
- `sl-rozaj-biske-1994` → `sl-rozaj-biske-1994`
- `en-US-u-ca-gregory-nu-latn` → unchanged
- `en-t-en-us-h0-hybrid` → `en-t-en-us-h0-hybrid`
- `x-Reaper-Local` → `x-reaper-local`
- `i-KLINGON` → `i-klingon`

Rejected:
- `en_US`, `en--US`, `en-u`, `en-x`, `x`, `en-abcdefghi`
- repeated variants such as `en-rozaj-ROZAJ`
- repeated singletons such as `en-a-foo-A-bar`

## 9. Acceptance criteria

- Reaper exposes the parser through its native C17 core and runs the conformance tests in CTest.
- Pytyliki exposes the parser through its native C11 core and runs the same conformance tests in CTest.
- Both implementations return the same normalized output and failure class for the shared vectors.
- Tests cover common languages, script/region forms, extlangs, variants, Unicode/transformed extensions, private use, grandfathered tags, duplicates, malformed separators, null arguments, and the 255-byte bound.
- Repository i18n checks continue to verify catalog completeness and stable message IDs.
- No claim is made that the parser alone performs IANA registry validation, CLDR formatting, RFC 4647 lookup, or complete end-user localization.
