# GitHub Linguist readiness for Reaper

**Snapshot date:** 2027-01-01  
**Status:** editor grammar is available; upstream GitHub Linguist recognition is not yet accepted.

## Existing contribution assets

- The normative language canon names **Reaper** and defines `.rpr` as its canonical source extension.
- The repository contains a TextMate grammar with scope `source.reaper`.
- The repository is licensed under Apache-2.0. Linguist's current grammar-license allow-list includes Apache-2.0.
- VS Code registers `.rpr` and `.rpr2` under the dedicated `reaper` language ID; `.most` and `.ka` remain explicit localized profiles.
- An authored representative sample is available at [examples/flow.rpr](../examples/flow.rpr).

These assets prepare a technically coherent editor/grammar contribution. They do not automatically make GitHub.com recognize the language.

## Why an upstream PR is not ready

The current Linguist contribution instructions require at least **2,000 indexed files for an ordinary extension**, excluding forks, and reasonable distribution across distinct users and repositories. The maintainers use a lower threshold only for names/extensions expected to occur once per repository. They also require an approved TextMate grammar, representative real-world samples with source/license attribution, and passing project tests.

GitHub Code Search was checked on 2027-01-01:

- `extension:rpr`: **1,976** public results in the global search snapshot, already below 2,000 before fork exclusions.
- `extension:rpr user:Ivan-VHS`: **1,816** results. The returned files are concentrated in `Ivan-VHS/Reaper` rather than independently adopted across repositories and users.
- The global result set includes unrelated formats and data files using `.rpr`, so this extension is not yet uniquely associated with Reaper.

Search evidence: [all public `.rpr` code results](https://github.com/search?q=extension%3Arpr&type=code) · [`.rpr` results under Ivan-VHS](https://github.com/search?q=extension%3Arpr+user%3AIvan-VHS&type=code).

Opening an upstream PR now would conflict with Linguist's published usage requirements. Do not inflate the count with generated files, duplicate samples, forks, or placeholder repositories.

## Upstream submission gate

Re-evaluate only after independent projects and users adopt Reaper for real source code. For each proposed extension:

1. Confirm that the current GitHub Code Search count exceeds the applicable threshold after excluding forks.
2. Confirm that the files are actual Reaper programs rather than unrelated data and that they are spread across independent users and repositories.
3. Keep `editors/textmate/Reaper.tmLanguage.json` aligned with the normative grammar and the language conformance fixtures.
4. Supply small, representative, authored samples with source URLs and explicit licensing. The repository's Apache-2.0 license is on Linguist's current grammar-license allow-list.
5. In a fork of `github-linguist/linguist`, add a `Reaper` entry to `lib/linguist/languages.yml` without manually inventing a `language_id`; import the grammar using the Linguist script; add samples; generate IDs with `script/update-ids`.
6. Run `bundle exec rake test` and `bundle exec script/cross-validation --test` in the Linguist checkout.
7. Open a PR using the Linguist PR template and include the exact code-search links, usage distribution evidence, and sample provenance.

The initial candidate metadata should register only `.rpr`:

```yaml
Reaper:
  type: programming
  ace_mode: text
  extensions:
    - .rpr
  tm_scope: source.reaper
```

Do not add `.rpr2`, `.most`, or `.ka` to Linguist until each extension independently satisfies the real-use threshold and its language/profile identity is documented. Linguist assigns `language_id`; do not guess or hard-code it.

## Maintainer references

- [Linguist agent contribution instructions](https://github.com/github-linguist/linguist/blob/main/AGENTS.md)
- [Linguist contributing guide](https://github.com/github-linguist/linguist/blob/main/CONTRIBUTING.md)
- [How Linguist detects source files](https://github.com/github-linguist/linguist/blob/main/docs/how-linguist-works.md)
- [Reaper language canon](LANGUAGE_CANON.md)
- [Reaper TextMate grammar](../editors/textmate/Reaper.tmLanguage.json)
