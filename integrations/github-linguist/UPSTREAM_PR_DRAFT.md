<!-- FUTURE DRAFT ONLY. DO NOT SUBMIT UNTIL THE USAGE AND DISTRIBUTION GATES ARE MET. -->

## Description

Add Reaper as a programming language with canonical `.rpr` source files and the Apache-2.0 licensed `source.reaper` TextMate grammar.

## Checklist — do not mark incomplete items

- [ ] The `.rpr` extension meets the current 2,000 indexed non-fork file requirement in the last year.
- [ ] Public search results demonstrate reasonable distribution across independent `user/repo` combinations after filtering out the primary owner.
- [ ] External results have been manually reviewed and are actual Reaper source, not ILWIS, REC Studio, RE-EDS or other `.rpr` data formats.
- [x] A TextMate-compatible grammar is available: https://github.com/Ivan-VHS/Reaper/blob/main/integrations/github-linguist/grammar/Reaper.tmLanguage.json
- [x] The grammar source repository is licensed under Apache-2.0, which is on Linguist's approved license list.
- [x] Three real-world samples are included with original source URLs and per-sample Apache-2.0 license declarations.
- [x] Candidate language metadata is prepared with `type: programming`, `ace_mode: text`, `.rpr` and `tm_scope: source.reaper`.
- [x] The `language_id` field is omitted so `script/update-ids` can generate it.
- [ ] Any required heuristic for `.rpr` collision is accepted by Linguist maintainers and passes the regex compatibility check.
- [ ] `bundle exec rake test` passes in the Linguist checkout.
- [ ] `bundle exec script/cross-validation --test` passes in the Linguist checkout.

## Search evidence

- Global non-fork: https://github.com/search?q=extension%3Arpr+-is%3Afork&type=code
- Outside primary owner: https://github.com/search?q=extension%3Arpr+-user%3AIvan-VHS&type=code
- Reaper function marker outside primary owner: https://github.com/search?q=extension%3Arpr+craft+-user%3AIvan-VHS&type=code
- Reaper yield marker outside primary owner: https://github.com/search?q=extension%3Arpr+yield+-user%3AIvan-VHS&type=code

## Samples and licenses

| Sample | Original source | License |
|---|---|---|
| `combat-policy.rpr` | https://github.com/Ivan-VHS/Reaper/blob/main/applications/hope_you_rise/combat_policy.rpr | Apache-2.0 |
| `responses-request.rpr` | https://github.com/Ivan-VHS/Reaper/blob/main/applications/vhs_agent_code_helper/src/provider/request_contract.rpr | Apache-2.0 |
| `repo-forge-pathway.rpr` | https://github.com/Ivan-VHS/Reaper/blob/main/applications/repo_forge/rpr/pathway.rpr | Apache-2.0 |

## Color

- Hex value: `#F5C518`
- Rationale: Reaper's established high-contrast signal-yellow identity.

## Status

This draft is intentionally not submitted while the public adoption evidence is below the published requirements.
