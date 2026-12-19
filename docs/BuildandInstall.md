# Build and Install

Build _At A Glance_ from a fresh checkout, then try it on an emulator or watch. Use the same checkout to set up your editor and prepare the PBW for the Pebble App Store.

## Adjacent

- [Contributing](Contributing.md) for making and reviewing a change.
- [Validation](Validation.md) for choosing what to test before a change or release.

## Developer Setup

Install Node.js and follow [Pebble SDK instructions](https://developer.repebble.com/sdk/) for your operating system. They cover `uv`, Pebble Tool, and the SDK. Check that `pebble --version` works in your terminal.

From the repository root, install locked dependencies and build:

```sh
npm ci
uv sync --locked
pebble build
```

`npm ci` installs PebbleKit JS dependencies and build tools, including UglifyJS, from `package-lock.json`. `uv sync --locked` creates the Python 3.13 environment in `.venv` and installs Yang and Ruff from `uv.lock`. Run both install commands again when their lockfiles change. The build writes both bundles listed under [Publishing](#publishing).

If you're contributing, make sure `zsh`, `python3`, `clang`, `shfmt`, and `clang-format` are on your `PATH`. The build and QA wrapper calls `python3` directly, so make sure it resolves to Python 3.13 in the shell that runs it. On macOS, install both shell and C formatters with `brew install shfmt clang-format`. Enable this repository’s Git hooks with `zsh setup-git-hook.sh`.

## Install a local build

### Emulator Install

```sh
pebble install --emulator emery
```

Use `emery`, `flint`, `chalk`, `gabbro`, `aplite`, `diorite`, or `basalt` to select the emulator you want. The wrapper installs `build/at-a-glance-publish.pbw`:

```sh
./aag-build-qa.sh --build
./aag-build-qa.sh --install emery
```

After installation, follow [Clay config page checks](Validation.md#config-page) to test the settings form. See the [QA README](../qa/README.md) to run a repeatable plan and review its screenshots.

### Watch Install

Enable Developer Connection in the Pebble mobile app and use the IP address it shows in place of `YOUR_PHONE_IP`:

```sh
pebble install --phone YOUR_PHONE_IP build/at-a-glance-publish.pbw
```

### Emulator Recovery

If the emulator stops responding, stop it and try the install again. To clear saved emulator state as well, run:

```sh
pebble kill --force
pebble wipe
```

Use `./aag-build-qa.sh --kill emery` to stop Emery. Use `./aag-build-qa.sh --nuclear` to stop all emulators, wipe their state, and force a clean build.

## Work in VS Code

Open the repository folder after setup. Install extensions from VS Code’s workspace recommendations and enable the Microsoft Python and Python Debugger extensions. Use **Python: Select Interpreter** to pick `.venv/bin/python` if the workspace is using another interpreter.

Python formats on save. The YAPF extension calls `.venv/bin/yang` with `.style.yapf`, just as the npm formatter and pre-commit hook do. To lint the harness, run `uv run --locked ruff check tools/harness_py`.

Use **Testing** to browse Python tests or **Debug harness unit tests** in **Run and Debug** to run the suite with breakpoints. See [QA harness test commands](../qa/README.md#add-a-plan-or-test-the-harness) to run the suite or a single case from the terminal.

For clangd, run `./aag-build-qa.sh --build-clean` to refresh `compile_commands.json`. The clean build gives clangd include paths and compiler flags from that build.

## Build logs and compiler data

### Pebble Tool SDK/Waf

Both build commands use the Pebble SDK toolchain. The wrapper hands the build to `ataglanceharness.py` and then to `PebbleAdapter.build()`. The adapter puts the active SDK's compiler first on `PATH` for Waf configure and build. That change is scoped to those Waf subprocesses.

A verbose wrapper build captures output in `build.log`. On failure the log includes the Python traceback, while the terminal shows extracted compiler diagnostics. A normal wrapper build skips the verbose log.

`compilerdbgenerator.py` reads Emery compiler commands from the verbose log and writes `compile_commands.json` using the same SDK compiler as the build. It includes existing C and header files under `src/`. An incremental `--build-verbose` can succeed without compiling any files. Use `--build-clean` when you need a new compiler database.

## Publishing

Run `./aag-build-qa.sh --build` to produce both PBWs:

| File | Use |
| --- | --- |
| `build/at-a-glance.pbw` | Local development bundle with the standalone JavaScript source map and Clay's embedded settings script and map. |
| `build/at-a-glance-publish.pbw` | Use for emulator installs through the Python harness, watch installs for release validation, and app store upload. `wscript` omits both source maps and minifies Clay's embedded settings script, then minifies the JavaScript bundle. |

`pebble logs` can still use the local `build/pebble-js-app.js.map`. Complete [release validation](Validation.md#release-validation) before uploading the publish PBW.
