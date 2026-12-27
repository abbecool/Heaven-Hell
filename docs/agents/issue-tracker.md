# Issue tracker: GitHub

Use `gh` for issues and specs. Before the first creation each session,
verify `gh repo view --json nameWithOwner` returns `abbecool/Heaven-Hell`.
If it differs, confirm the target with the user.

**PRs as a request surface: no.**

- Publish: `gh issue create --title "..." --body "..."`.
- Fetch: `gh issue view <n> --json number,title,body,labels,comments`.
- List: `gh issue list --state open`, optionally with `--label`.
- Label: `gh issue edit <n> --add-label "..."` or `--remove-label "..."`.
- Explain with `gh issue comment <n> --body "..."` before `gh issue close <n>`.
- Use native sub-issues and blocking dependencies. If unavailable, start
  the child body with `Part of #<parent>` and `Blocked by: #<n>`.
  Work is unblocked when every blocker is closed.

For /wayfinder, label the map `wayfinder:map` and children `wayfinder:<type>`.
Claim the first open, unassigned, unblocked child in map order with
`gh issue edit <n> --add-assignee "@me"`. Comment, close, then link the
decision under the map's Decisions so far heading.
