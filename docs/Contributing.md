# Contributing

Start with a build you can run, make one focused change, and give the reviewer enough evidence to see what it does.

## Adjacent

- [Build and Install](BuildandInstall.md) for setup, builds, and installation.
- [Validation](Validation.md) for choosing checks and reviewing evidence.
- [RAID Log](RAID_LOG.md) for decisions behind the current design.

## Prepare the repository

```sh
git clone https://github.com/jhatax/at-a-glance.git
cd at-a-glance
```

Follow [Developer Setup](BuildandInstall.md#developer-setup) to install project dependencies, build the watch face, and enable this repository’s Git hooks. If you use VS Code, follow [Work in VS Code](BuildandInstall.md#work-in-vs-code) to set up the interpreter, tests, and clangd.

## Make a change

1. Update `main` and make a branch for the change.

   ```sh
   git switch main
   git pull --ff-only origin main
   git switch -c my-fix
   ```

2. Find the source owner and read relevant decisions. The [implementation map](WatchfaceImplementationFlow.md) tells you where to start. [Runtime Architecture](RuntimeArchitecture.md) explains runtime ownership boundaries.
3. Follow the change through its callers, tests, and documentation. A settings or message change may reach Clay, PKJS, the manifest, C, and the QA harness. Use the [settings change checklist](SettingsandConfiguration.md#change-checklist) to trace that path.
4. Run the smallest check that covers the behavior you changed. Use [Validation](Validation.md#choose-a-validation-path) to choose the test and the evidence to review.
5. Review the diff, generated files, and current evidence before staging. Keep the change focused and preserve unrelated edits.

## Run local checks

Pick the command that fits the change:

| If you want to… | Run |
| :-- | :-- |
| Check Markdown without rewriting it | `npm run docs:check` |
| Run one unit suite | `npm run test:js`, `npm run test:native`, or [QA harness test commands](../qa/README.md#add-a-plan-or-test-the-harness) |
| Run the repository test sequence, including emulator QA | `npm test` |
| Format the tracked source, check Markdown, and run the test sequence | `npm run check` |

See [Automated tests](Validation.md#automated-tests) for `npm test` setup and the build it runs before emulator install. Review formatter changes from `npm run check` before staging. The VS Code **QA: Smoke Test (emulator)** task runs `qa-smoke`.

Use the [Native C guide](../tests/native/README.md) for focused runs and the full device matrix. Use the [JS guide](../tests/js/README.md) to run a single file or case, and the [QA guide](../qa/README.md) for emulator plans and reports.

## Keep the code easy to follow

- Keep feature inputs narrow. Pass only frames, palette, and state needed by that feature. The watchface owns `WatchfaceSurface`. Follow the [dispatch flow](RuntimeArchitecture.md#2-runtime-event-flow) when adding or changing an element.
- Keep rendering callbacks focused on drawing. Use fixed-size buffers, `snprintf`, integer geometry, capability guards, and paired cleanup. Palette changes repaint. New data refreshes affected parts, and optional icons never block required text.
- Use the project's `.clang-format` and aim for 100 columns in C and headers. Keep vendored Clar files at the pinned upstream revision.
- Keep PebbleKit JS compatible with its CommonJS runtime. Validate messages, guard optional APIs, and handle failures explicitly.
- Keep the QA handoff simple. zsh prepares the environment. Python owns the plan, execution, reports, and screenshots.

`npm run format` runs shfmt, Yang with `.style.yapf`, clang-format, and Prettier on their respective tracked files.

## Check a visual change

For a layout, palette, or glyph change, run the affected render path and inspect screenshots. Use [User Interface](UserInterface.md) for current visual evidence and [Visual Vocabulary](VisualVocabulary.md) for rules that govern the display.

For broader glyph work, use `glyph-lab` before changing the production renderer. Identify each state the glyph must express, then check it in color and black and white on Emery, Flint, Chalk, and Gabbro. Port selected drawing rules and check the final watch face at watch scale.

## Update docs

Use the [Documentation Ontology](DocumentationOntology.md) to find the page that owns the change. Explain enough for its reader to act, then link to the source or guide that supplies the next level of detail. Follow its [scope and navigation rules](DocumentationOntology.md#document-scope-and-navigation).

Keep prose on one logical line so the editor can wrap it. Preserve breaks that give lists, tables, blockquotes, and code fences their structure. Use `npm run docs:reflow` to repair unwanted prose breaks and `npm run docs:check` to verify them.

For a QA change, update the [operator guide](../qa/README.md), [plan grammar](../qa/docs/WritingTestCasesAndPlans.md), or [implementation flow](../qa/docs/QAHarnessImplementationFlow.md) where the behavior changed. If the change establishes a durable contract, record the decision in [Settled QA Harness Decisions](../qa/QAHarness-RAID_LOG.md).

## Review and commit

Use [manual QA and release checks](Validation.md) when the change needs emulator, visual, or device evidence.

- Run relevant checks and review the full diff, including `git diff --check`.
- Stage only intended files and review the staged diff.
- Record what changed, what you tested, where to find the evidence, and what still needs a check.

**Commit support**

- Pre-commit formats staged files, checks Markdown, and runs Python, Native C, and JS unit tests. It restages each originally staged file in full, so review those files for unrelated edits before committing.
- Pre-push runs `npm test`, which includes the `visual-refresh` emulator plan, then runs a clean build with `./aag-build-qa.sh --bc`.

## Read Next

- [Runtime Architecture](RuntimeArchitecture.md) for runtime ownership and lifecycle.
- [Settings and Configuration](SettingsandConfiguration.md) for settings and message contracts.
- [Native C tests](../tests/native/README.md) and [JS tests](../tests/js/README.md) for running, debugging, and adding cases.
- [QA README](../qa/README.md) for emulator plans and run evidence.
- [Collaboration retrospective](../LessonsLearned/CollaborationRetrospective.md) for the team's agreements on review, evidence, and scope.
