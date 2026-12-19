# piconoise agent rules

Keep code and comments short, concise and human readable. No title for a single paragraph.

## Code

- Change files with the Edit and Write tools only, never with shell or Python scripts. Shell is for builds and tools.
- Single source of truth, strictly: every number and rule is defined ONCE.
  - Used once in code: a plain literal. Used twice or more: one named constant.
  - Related values (default, step, maximum) sit on adjacent lines.
  - Never repeat a value in a comment, doc or another file. Use its name, derive it, or leave it out: a comment that only repeats a number does not need it.
  - Only the README may restate values, and only the essentials.
  - Search the repo for each number you add or change.
- Justify every numeric constant with a comment: the derivation or constraint, never an arbitrary value.
- Everything tuned by ear lives in `tuning.h`, and only that. System constants and math stay with their code.

## Docs

Update the docs whenever things change.

- `docs/datasheets/`: we already have the Pico 2 and RP2350 datasheets. Read those; don't fetch them from the web.
- `docs/plan.md`: record what is implemented and any new planned work, in a few lines each. It is a status summary, not a journal: no dates, no test results, no history.
- `README.md`: follow the rules below.

## README

The README is an introduction for someone finding the project. Keep it high level: description, supported hardware, build, use.

The "Status" section is a list of currently supported features and HW. Update it whenever either changes. Plans, milestones and design detail belong in `docs/`.
