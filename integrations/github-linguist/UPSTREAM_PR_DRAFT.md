<!-- FUTURE DRAFT ONLY. Do not submit while any adoption or classifier checklist item remains unchecked. -->

## Description

Add Reaper as a programming language with canonical `.rpr` source files and the Apache-2.0 licensed `source.reaper` TextMate grammar.

## Checklist:

- [ ] **I am adding a new language.**
  - [ ] The extension of the new language is used in hundreds of repositories on GitHub.com.
    - Current stricter maintainer gate: at least 2,000 indexed files for an ordinary extension in the last year, excluding forks, with reasonable distribution across independent `user/repo` combinations.
    - Search results for the extension (refresh before submission):
      - https://github.com/search?type=code&q=NOT+is%3Afork+path%3A*.rpr+craft
      - https://github.com/search?type=code&q=NOT+is%3Afork+path%3A*.rpr+yield
    - Supplemental owner-excluded results:
      - https://github.com/search?q=extension%3Arpr+-user%3AIvan-VHS&type=code
  - [x] I have included real-world usage samples for the `.rpr` extension in the contribution kit.
    - Sample sources:
      - https://github.com/Ivan-VHS/Reaper/blob/main/applications/hope_you_rise/combat_policy.rpr
      - https://github.com/Ivan-VHS/Reaper/blob/main/applications/vhs_agent_code_helper/src/provider/request_contract.rpr
      - https://github.com/Ivan-VHS/Reaper/blob/main/applications/repo_forge/rpr/pathway.rpr
    - Sample licenses: Apache-2.0 for each sample; see `sample-manifest.json`.
  - [x] I have included a syntax highlighting grammar: https://github.com/Ivan-VHS/Reaper/blob/main/integrations/github-linguist/grammar/Reaper.tmLanguage.json
  - [x] I have added a color.
    - Hex value: `#F5C518`
    - Rationale: Reaper's established high-contrast signal-yellow identity.
  - [ ] I have included an upstream-tested heuristic to distinguish Reaper from other formats using `.rpr`.
    - Candidate fragment: `heuristics.fragment.yml` (not submitted or maintainer-approved).

## Additional test and classifier evidence

- [x] Reaper-side tests verify the metadata, grammar scope, sample provenance, sample Git blob SHAs, source signature and negative collision fixtures.
- [ ] Linguist's own tests pass: `bundle exec rake test`.
- [ ] Linguist cross-validation passes: `bundle exec script/cross-validation --test`.
- [ ] The proposed `.rpr` signature has been validated against Linguist's actual heuristic/classifier implementation and approved by maintainers.

## Current decision

Do not submit this PR yet. The 2027-01-01 search snapshot records 1,996 global non-fork `.rpr` files, below the 2,000 ordinary-extension threshold. Excluding `Ivan-VHS` leaves 109 `.rpr` matches in 43 repositories; the two Reaper-specific `craft` and `yield` probes return zero. The inspected external files include ILWIS metadata and REC Studio project lists, not Reaper programs.

The draft is intentionally incomplete. Do not mark the adoption, external-distribution or upstream-heuristic checkboxes complete until independent public projects actually use Reaper and Linguist maintainers confirm the extension-disambiguation approach.
