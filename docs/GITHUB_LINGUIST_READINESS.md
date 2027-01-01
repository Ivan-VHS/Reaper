# GitHub Linguist readiness for Reaper

**Evidence snapshot:** 2027-01-01  
**Technical preparation:** implemented in this repository  
**GitHub Linguist registration:** not yet accepted; upstream submission is blocked by public adoption and extension ambiguity.

## Current upstream requirements

The current Linguist maintainer instructions require:

- At least **2,000 indexed files in the last year**, excluding forks, for an extension expected to occur more than once per repository.
- At least **200 indexed files** for a filename/extension expected to occur once per repository.
- A reasonable distribution across independent `user/repo` combinations. Maintainers may filter out a primary language owner's results with `-user:<username>`.
- A TextMate-compatible grammar under an approved license, representative real-world samples, source URLs, and per-sample license declarations.
- The language entry must omit `language_id` initially; Linguist generates it with `script/update-ids`.
- The provided PR template must be completed and the Linguist test suite must pass.

Authoritative requirements: [AGENTS.md](https://github.com/github-linguist/linguist/blob/main/AGENTS.md) · [CONTRIBUTING.md](https://github.com/github-linguist/linguist/blob/main/CONTRIBUTING.md) · [PR template](https://github.com/github-linguist/linguist/blob/main/.github/PULL_REQUEST_TEMPLATE.md).

## Evidence snapshot

GitHub Code Search API queries were checked on 2027-01-01. The evidence and repo distribution are preserved in [`integrations/github-linguist/evidence/2027-01-01.json`](../integrations/github-linguist/evidence/2027-01-01.json).

| Query | Results | Meaning |
|---|---:|---|
| `extension:rpr -is:fork` | **1,996** | Global non-fork snapshot; four below the 2,000 ordinary-extension threshold. |
| `extension:rpr user:Ivan-VHS` | **1,816** | Results attributed to the language owner's account, concentrated in `Ivan-VHS/Reaper`. |
| `extension:rpr -is:fork -user:Ivan-VHS` | **109** | External `.rpr` files across **43 repositories**; these are not verified Reaper programs. |
| `extension:rpr craft -user:Ivan-VHS` | **0** | No external results containing the Reaper function keyword probe. |
| `extension:rpr yield -user:Ivan-VHS` | **0** | No external results containing the Reaper return keyword probe. |

The extension results outside `Ivan-VHS` include unrelated formats: an ILWIS representation file, a REC Studio prototype-list file, and scientific RE-EDS coordinate data. These are not evidence of Reaper adoption. The owner-excluded search therefore does not show independent use of the Reaper language.

The current Reaper git tree also contains 2,122 `.rpr` paths in one repository. That is a useful project corpus, but it cannot substitute for independent adoption or broad distribution. Generated, duplicated, or placeholder files are not a legitimate way to satisfy Linguist's usage requirement.

Search links: [global non-fork `.rpr`](https://github.com/search?q=extension%3Arpr+-is%3Afork&type=code) · [outside Ivan-VHS](https://github.com/search?q=extension%3Arpr+-is%3Afork+-user%3AIvan-VHS&type=code) · [external `craft` probe](https://github.com/search?q=extension%3Arpr+craft+-is%3Afork+-user%3AIvan-VHS&type=code) · [external `yield` probe](https://github.com/search?q=extension%3Arpr+yield+-is%3Afork+-user%3AIvan-VHS&type=code).

## Extension ambiguity

`language.yml` in Linguist currently has no `.rpr` mapping. However, public `.rpr` files already exist for unrelated formats. A simple `extensions: [".rpr"]` entry would risk attributing those unrelated files to Reaper. The contribution kit therefore includes a conservative Reaper source signature and negative fixtures; it does not silently claim that the extension is uniquely used by Reaper.

The candidate signature uses two independent source features: a line-start `craft` function declaration and a `yield` token anywhere in the source. The latter is not line-anchored because the implemented Reaper grammar permits `yield` inside inline blocks. This signature is tested against real Reaper sample sources and non-Reaper `.rpr` fixtures. If Linguist maintainers require an upstream heuristic, the candidate fragment is documented in [`heuristics.fragment.yml`](../integrations/github-linguist/heuristics.fragment.yml). It must be reviewed against the actual Linguist classifier before being submitted.

## Implemented contribution package

- Candidate `languages.yml` entry with `type: programming`, `.rpr`, `source.reaper`, `ace_mode: text`, an explicit interpreter and a Reaper yellow color. The `language_id` is deliberately omitted.
- TextMate grammar with the Linguist-facing file type restricted to `.rpr`, and matching editor grammars for `.rpr` / `.rpr2`, `.most`, and `.ka`.
- Three representative source samples copied byte-for-byte from active Reaper modules, with source URLs, Git blob IDs and per-sample Apache-2.0 license declarations.
- A PR draft aligned to the current Linguist template.
- A Python readiness auditor and unit tests for the manifest, grammar, samples, license, source signature, false positives and adoption snapshot.
- A Reaper CI gate that syntax-checks each sample and runs the readiness tests.

Open [`integrations/github-linguist/README.md`](../integrations/github-linguist/README.md) for the complete package and the one-command validation.

## Why the upstream PR is still blocked

The code-side requirements are now represented as checked-in artifacts. The remaining blockers are not implementable by editing Reaper alone: external projects must independently adopt the language, and the `.rpr` collision must be resolved to the Linguist maintainers' satisfaction. The readiness auditor returns `NOT_READY` until the public evidence supports submission. It is deliberately not possible to turn a repository-local sample count into an external adoption claim.

## Submission sequence once usage qualifies

1. Re-run the public Code Search queries and manually review a random selection of non-fork results.
2. Confirm at least 2,000 relevant files for `.rpr` in the last year, with broad independent distribution after filtering out the primary owner's results.
3. Ask Linguist maintainers to review the `.rpr` extension ambiguity and the proposed signature heuristic.
4. In a fork of `github-linguist/linguist`, add the candidate entry to `lib/linguist/languages.yml` without `language_id`, import the approved grammar using `script/add-grammar`, add the three sample files under `samples/Reaper/`, and run `script/update-ids`.
5. Complete the upstream PR template, listing every sample URL and its Apache-2.0 license.
6. Run `bundle exec rake test` and `bundle exec script/cross-validation --test`; open the upstream PR only after all gates pass.

Do not add `.rpr2`, `.most`, or `.ka` to Linguist in the same change. Each extension/profile needs its own usage evidence and collision review.

## Grammar license

The Reaper repository and its grammar/samples are covered by Apache License 2.0. Linguist's current `vendor/licenses/config.yml` allow-list includes `apache-2.0`. See the [Reaper license](../LICENSE) and [Linguist license allow-list](https://github.com/github-linguist/linguist/blob/main/vendor/licenses/config.yml).

## References

- [How Linguist works](https://github.com/github-linguist/linguist/blob/main/docs/how-linguist-works.md)
- [Linguist overrides](https://github.com/github-linguist/linguist/blob/main/docs/overrides.md)
- [Reaper language canon](LANGUAGE_CANON.md)
- [Reaper TextMate grammar](../editors/textmate/Reaper.tmLanguage.json)
- [Linguist submission kit](../integrations/github-linguist/README.md)
