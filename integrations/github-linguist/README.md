# GitHub Linguist contribution kit — Reaper

**State:** technically prepared; upstream submission remains blocked by public adoption and extension-collision evidence.

This folder prepares a reproducible future contribution to `github-linguist/linguist`. It does not claim that GitHub.com already recognizes Reaper.

## Package contents

- `reaper-language.yml` — candidate `languages.yml` entry with no `language_id`; Linguist must generate that ID.
- `grammar/Reaper.tmLanguage.json` — Linguist-facing TextMate grammar for canonical `.rpr` only, scope `source.reaper`.
- `sample.rpr` and `samples/Reaper/` — three real source samples from active Reaper code.
- `sample-manifest.json` — original source URLs, blob SHAs, purpose and per-sample Apache-2.0 license.
- `evidence/2027-01-01.json` — public search snapshot, independent-repository distribution and verified extension collisions.
- `source-signature.json` and `heuristics.fragment.yml` — candidate source discriminator for maintainer review, not a claim of current Linguist support.
- `UPSTREAM_PR_DRAFT.md` — draft based on the current upstream PR template, with outstanding gates left unchecked.

## License and sample provenance

The grammar and all samples originate in `Ivan-VHS/Reaper`, which is licensed under Apache-2.0. Apache-2.0 is on Linguist's approved grammar-license list. See the [grammar](grammar/Reaper.tmLanguage.json), [sample manifest](sample-manifest.json) and [license](../../LICENSE).

The primary `sample.rpr` is a real game-domain policy module. The other samples demonstrate an HTTP-provider request contract and a repository workflow module; they are not tutorial-only placeholders. Their copied bytes are unchanged from the listed source files.

## Local validation

```bash
python -m unittest tests.test_github_linguist_readiness -v
python tools/check_github_linguist_readiness.py
for source in integrations/github-linguist/samples/Reaper/*.rpr; do
  python -m reaper --check "$source"
done
python -m reaper --check integrations/github-linguist/sample.rpr
```

`UPSTREAM_STATUS:NOT_READY` is the expected current report: the technical package can be valid while the external adoption gate remains blocked.

## Proposed Linguist metadata

The proposal registers `.rpr` only. `.rpr2`, `.most` and `.ka` are opt-in or localized profiles and are intentionally excluded from this upstream request.

The proposed language color is Reaper's signal yellow (`#F5C518`). `ace_mode: text` is used because Linguist has no dedicated Ace mode for Reaper. The `reaper` interpreter name matches the project CLI.

## Current public adoption blocker

The 2027-01-01 search snapshot has 1,996 global non-fork `.rpr` matches, below the 2,000 threshold for an ordinary extension. After excluding `Ivan-VHS`, 109 results remain across 43 repositories. The `craft` and `yield` Reaper-source probes return no external results. The reviewed examples include ILWIS metadata and REC Studio prototype lists, not Reaper programs.

Do not manufacture additional source files, duplicate samples, forks or placeholder repositories to inflate the count. The required evidence must come from genuine external use.

## Upstream submission sequence

1. Refresh the search snapshot and use the current exact queries required by the Linguist PR template.
2. Manually review a random selection of external, non-fork results; establish that the files are actual Reaper programs and widely distributed.
3. Ask Linguist maintainers to review `.rpr` collisions and confirm whether a heuristic is required and supported for this case.
4. In a fork of `github-linguist/linguist`, add `reaper-language.yml` to `lib/linguist/languages.yml` without `language_id`, import the grammar with `script/add-grammar`, copy samples under `samples/Reaper/` and run `script/update-ids`.
5. Complete all applicable sections of the actual `.github/PULL_REQUEST_TEMPLATE.md`, including direct sample URLs and individual licenses.
6. Run `bundle exec rake test` and `bundle exec script/cross-validation --test` in the Linguist checkout.
7. Submit upstream only after the usage, distribution, license, grammar, collision and test gates pass.

## Maintainer references

- [Linguist AGENTS.md](https://github.com/github-linguist/linguist/blob/main/AGENTS.md)
- [Linguist CONTRIBUTING.md](https://github.com/github-linguist/linguist/blob/main/CONTRIBUTING.md)
- [Current Linguist PR template](https://github.com/github-linguist/linguist/blob/main/.github/PULL_REQUEST_TEMPLATE.md)
- [How Linguist works](https://github.com/github-linguist/linguist/blob/main/docs/how-linguist-works.md)
- [Reaper language canon](../../docs/LANGUAGE_CANON.md)
- [Reaper Linguist readiness report](../../docs/GITHUB_LINGUIST_READINESS.md)
