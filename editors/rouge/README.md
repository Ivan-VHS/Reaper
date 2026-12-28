# Reaper Spectrum for Rouge / GitLab

GitLab's repository file views, merge request diffs and commit diffs use Rouge for server-side highlighting. Its Web IDE uses Monaco; the matching Reaper adapters are in \`editors/monaco/\` and \`editors/highlightjs/\`.

## Local Rouge use

Install the Rouge gem, load \`reaper.rb\`, then register \`Rouge::Lexers::Reaper\` in the host application's lexer registry. Exact registration differs by host; GitLab.com requires an upstream Rouge/GitLab change and does not load repository-local Ruby lexers.

The lexer uses the \`reaper\` tag and \`.rpr\` / \`.most\` extensions. Theme implementations should map the emitted roles to the Reaper Spectrum dark/light palette documented in \`editors/web/README.md\`.

## Upstream boundary

GitLab.com cannot be changed from this repository. Public hosted support requires an accepted lexer in Rouge and GitLab's language loader / extension mapping. Self-managed GitLab administrators can evaluate a locally installed custom lexer according to their supported deployment policy.
