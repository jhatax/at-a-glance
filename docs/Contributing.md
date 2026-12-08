# Contributing

Start with a build you can run, make one focused change, and give the reviewer enough evidence to see what it does.

## Adjacent

- [Build and Install](BuildandInstall.md) for setup, builds, and installation.
- [Validation](Validation.md) for choosing checks and reviewing evidence.
- [RAID Log](RAID_LOG.md) for the decisions behind the current design.

## Prepare the repository

```sh
git clone https://github.com/jhatax/at-a-glance.git
cd at-a-glance
```

Follow [Developer Setup](BuildandInstall.md#developer-setup) to install the dependencies, build the watch face, and enable the Git hooks. If you use VS Code, follow [Work in VS Code](BuildandInstall.md#work-in-vs-code) to set up the interpreter, tests, and clangd.

## Make a change

1. Update `main` and make a branch for the change.

   ```sh
   git switch main
   git pull --ff-only origin main
   git switch -c my-fix
   ```

2. Find the source owner and read the decisions that apply. The [implementation map](WatchfaceImplementationFlow.md) tells you where to start. [Runtime Architecture](RuntimeArchitecture.md) explains the ownership boundaries.
3. Follow the change through its callers, tests, and documentation. A settings or message change may reach Clay, PKJS, the manifest, C, and the QA harness. Use the [settings change checklist](SettingsandConfiguration.md#change-checklist) to trace that path.
4. Run the smallest check that covers the behavior you changed. Use [Validation](Validation.md#choose-a-validation-path) to choose the test and the evidence to review.
5. Review the diff, generated files, and current evidence before staging. Keep the change focused and preserve unrelated edits.

## Run local checks

Pick the command that fits the change:

| If you want to… | Run |
| --- | --- |
| Check Markdown without rewriting it | `npm run docs:check` |
| Run one unit suite | `npm run test:js`, `npm run test:native`, or `npm run test:harness` |
| Run the repository test sequence, including emulator QA | `npm test` |
| Format the tracked source, check Markdown, and run the test sequence | `npm run check` |

`npm test` runs the Native C commit matrix, JS and Python unit tests, and the `visual-refresh` emulator plan. Build the watch face first and make sure the shell can find `aag-build-qa.sh` on `PATH` for the npm smoke script. Review formatter changes from `npm run check` before staging. The VS Code **QA: Smoke Test (emulator)** task runs `qa-smoke`.

To narrow a Python change to one case, pass its full name to unittest:

```sh
PYTHONPATH=tools/harness_py uv run --python 3.13 python -m unittest unittests.test_harness_correctness.HarnessCorrectnessTests.test_named_scenario_loads_and_expands
```

Use the [Native C guide](../tests/native/README.md) for focused runs and the full device matrix. Use the [JS guide](../tests/js/README.md) to run a single file or case, and the [QA guide](../qa/README.md) for emulator plans and reports.

## Keep the code easy to follow

- Keep feature inputs narrow. Pass the frames, palette, and state the feature needs. The watch face owns `WatchfaceSurface` and dispatches updates through `watchface_refresh()`.
- Keep rendering callbacks focused on drawing. Use fixed-size buffers, `snprintf`, integer geometry, capability guards, and paired cleanup. Palette changes repaint. New data refreshes the affected parts, and optional icons never block required text.
- Use the project's `.clang-format` and aim for 100 columns in C and headers. Keep the vendored Clar files at the pinned upstream revision.
- Keep PebbleKit JS compatible with its CommonJS runtime. Validate messages, guard optional APIs, and handle failures explicitly.
- Keep the QA handoff simple. zsh prepares the environment. Python owns the plan, execution, reports, and screenshots.

`npm run format` runs shfmt, Yang with `.style.yapf`, clang-format, and Prettier on their respective tracked files.

## Check a visual change

For a layout, palette, or glyph change, run the affected render path and inspect screenshots. Use [User Interface](UserInterface.md) for current visual evidence and [Visual Vocabulary](VisualVocabulary.md) for the rules the display follows.

For broader glyph work, use `glyph-lab` before changing the production renderer. Identify the states the glyph must express, then check it in color and black and white on Emery, Flint, Chalk, and Gabbro. Port the selected drawing rules and check the final watch face at watch scale.

## Update the docs

Use the [Documentation Ontology](DocumentationOntology.md) to find the page that owns the change. Give each page one question to answer. Explain enough for its reader to act, then link to the source or guide that supplies the next level of detail. Keep the navigation aligned with [Documentation Contracts](DocumentationContracts.md).

Keep prose on one logical line so the editor can wrap it. Preserve the breaks that give lists, tables, blockquotes, and code fences their structure. Use `npm run docs:reflow` to repair unwanted prose breaks and `npm run docs:check` to verify them.

For a QA change, update the [operator guide](../qa/README.md), [plan grammar](../qa/docs/WritingTestCasesAndPlans.md), or [implementation flow](../qa/docs/QAHarnessImplementationFlow.md) where the behavior changed. If the change establishes a durable contract, record the decision in [Settled QA Harness Decisions](../qa/settled-decisions.md).

## Review and commit

Run the relevant checks, read the full diff, and check it with `git diff --check`. Stage the intended files. In the review, say what changed, what you ran, where to find the evidence, and what still needs a check.

Pre-commit formats staged files, checks Markdown, and runs the Python, Native C, and JS unit tests. It restages the full contents of the files that were staged when it started, so review those files for unrelated edits before committing. Pre-push runs the same unit suites and a clean build. Use the [manual QA and release checks](Validation.md) when the change needs emulator, visual, or device evidence.

## Read Next

- [Runtime Architecture](RuntimeArchitecture.md) for runtime ownership and lifecycle.
- [Settings and Configuration](SettingsandConfiguration.md) for the settings and message contracts.
- [Native C tests](../tests/native/README.md) and [JS tests](../tests/js/README.md) for running, debugging, and adding cases.
- [QA README](../qa/README.md) for emulator plans and run evidence.
