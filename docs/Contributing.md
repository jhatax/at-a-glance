# Contributing

Start with a build you can run, make one focused change, and give the reviewer enough evidence to see what it does.

## Adjacent

- [Build and Install](BuildandInstall.md) for setup, builds, and installation.
- [Validation](Validation.md) for choosing checks and reviewing evidence.
- [RAID Log](RAID_LOG.md) for decisions behind the current design.

## Prepare the repository

Follow [Install Dependencies](BuildandInstall.md#install-dependencies) to clone, build, and install on an emulator. Then follow [Developer Setup](BuildandInstall.md#developer-setup) to install contributor tooling and enable this repository’s Git hooks. If you use VS Code, follow [Work in VS Code](BuildandInstall.md#work-in-vs-code) to set up the interpreter, tests, and clangd.

## Make a change

1. Update `main` and make a branch for the change.

   ```sh
   git switch main
   git pull --ff-only origin main
   git switch -c my-fix
   ```

2. Use [Find the code to change](#find-the-code-to-change) to pick a starting point.
3. Check which callers, tests, and docs your change affects.
4. Run the smallest check that covers the behavior you changed. Use [Validation](Validation.md#choose-a-validation-path) to choose the test and the evidence to review.
5. Review the diff, generated files, and current evidence before staging. Keep the change focused and preserve unrelated edits.

## Find the code to change

| I want to… | Start here |
| :-- | :-- |
| Move or resize something on the watch face | [Layout constants](../src/modules/layout_blueprints.h) and [frame calculations](../src/modules/layout_architect.c). |
| Change a theme color | [Base palettes](../src/modules/layout_stylist.c). |
| Find out why a reading hasn’t updated | [Runtime event flow](RuntimeArchitecture.md#2-runtime-event-flow) traces an event from input to redraw. |
| Change a setting | [Settings change checklist](SettingsandConfiguration.md#change-checklist) follows the value from the phone form to the watch. |
| Add a case to an emulator run | [Writing Test Cases and Plans](../qa/docs/WritingTestCasesAndPlans.md) shows how to write and preview a scenario. |

For any other change, use the [source map](WatchfaceImplementationFlow.md#watch-face-product-implementation-map) to find the file.

## Check a visual change

From the repository root, run the plan for what you changed. Each run wipes emulator state, builds the watch face, and takes screenshots. Add `--dry-run` to see which steps will run and which will be skipped before wiping anything.

| I changed… | Run | Look for |
| :-- | :-- | :-- |
| A weather icon | `./aag-build-qa.sh --exec smoke-weather` | The icon in both color and black and white. |
| The charging bolt or battery placement | `./aag-build-qa.sh --exec smoke-bolt` | The bolt stays in place when the bar moves and disappears when unplugged. |
| Layout or colors | `./aag-build-qa.sh --exec visual-refresh` | Both battery positions on round and rectangular screens. Check that text fits and stays readable when the theme changes. |

Open the screenshots from the run’s [summary report](../qa/README.md#read-results). If you want to try an icon on its own, open [Glyph Lab](../tools/glyph-lab).

## Update docs

Use the [Documentation Ontology](DocumentationOntology.md) to find the page that owns the change. Explain enough for its reader to act, then link to the source or guide that supplies the next level of detail. Follow its [scope and navigation rules](DocumentationOntology.md#document-scope-and-navigation).

Don't add artificial line-breaks, especially in `Markdown`. Preserve breaks that give lists, tables, blockquotes, and code fences their structure. Use `npm run docs:reflow` to repair unwanted prose breaks and `npm run docs:check` to verify them.

For a QA change, update the [operator guide](../qa/README.md), [plan grammar](../qa/docs/WritingTestCasesAndPlans.md), or [implementation flow](../qa/docs/QAHarnessImplementationFlow.md) where the behavior changed. If the change establishes a durable contract, record the decision in [Settled QA Harness Decisions](../qa/QAHarness-RAID_LOG.md).

## Review and commit

Use [manual QA and release checks](Validation.md) when the change needs emulator, visual, or device evidence.

- Run relevant checks and review the full diff, including `git diff --check`.
- Stage only intended files and review the staged diff.
- Record what changed, what you tested, where to find the evidence, and what still needs a check.

### Run local checks

Select the command that fits the change based on the table below:

| If you want to… | Run |
| :-- | :-- |
| Check Markdown without rewriting it | `npm run docs:check` |
| Run one unit suite | `npm run test:js`, `npm run test:native`, or [QA harness test commands](../qa/README.md#add-a-plan-or-test-the-harness) |
| Run the repository test sequence, including emulator QA | `PATH="$PWD:$PATH" npm test` |
| Format the tracked source, check Markdown, and run the test sequence | `PATH="$PWD:$PATH" npm run check` |

Both full sequences wipe emulator state. See [Before running npm test](Validation.md#before-running-npm-test) for the prerequisites and order of operations. Review formatter changes from `npm run check` before staging. The VS Code **QA: Smoke Test (emulator)** task runs `qa-smoke`.

Use the [Native C guide](../tests/native/README.md) for focused runs and the full device matrix. Use the [JS guide](../tests/js/README.md) to run a single file or case, and the [QA guide](../qa/README.md) for emulator plans and reports.

**Commit support**

- Pre-commit formats a private snapshot of the staged tree. It checks Markdown and runs Python, native C, and JS tests from that snapshot, so partially staged files are checked as they will be committed. If every check passes, the hook applies the formatting patch to the index and leaves your working files intact. [Staged snapshot decision](RAID_LOG.md#pre-commit-validates-the-staged-snapshot)
- Pre-push runs `npm test` and then a clean build with `./aag-build-qa.sh --bc`. The `visual-refresh` plan in `npm test` wipes saved emulator state. Put the repository on `PATH` for the push, as you would when running `npm test` directly. [Full test prerequisites](Validation.md#before-running-npm-test)

## Read Next

- [Runtime Architecture](RuntimeArchitecture.md) for runtime ownership and lifecycle.
- [Settings and Configuration](SettingsandConfiguration.md) for settings and message contracts.
- [Native C tests](../tests/native/README.md) and [JS tests](../tests/js/README.md) for running, debugging, and adding cases.
- [QA README](../qa/README.md) for emulator plans and run evidence.
- [Collaboration retrospective](../LessonsLearned/CollaborationRetrospective.md) for the team's agreements on review, evidence, and scope.
