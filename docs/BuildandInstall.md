# Build and Install

Build _At A Glance_ from a fresh checkout, then try it on an emulator or watch. Use the same checkout to set up your editor and prepare the PBW for the Pebble App Store.

## Adjacent

- [Contributing](Contributing.md) for making and reviewing a change.
- [Validation](Validation.md) for choosing what to test before a change or release.

## Developer Setup

Install Node.js and follow the [Pebble SDK instructions](https://developer.repebble.com/sdk/) for your operating system. They cover `uv`, Pebble Tool, and the SDK. Check that `pebble --version` works in your terminal.

From the repository root, install the locked dependencies and build:

```sh
npm ci
uv sync --locked
pebble build
```

`npm ci` installs the PebbleKit JS dependencies, Prettier, and TypeScript from `package-lock.json`. `uv sync --locked` creates the Python 3.13 environment in `.venv` and installs Yang and Ruff from `uv.lock`. Run the install commands again when their lockfiles change. The build writes `build/at-a-glance.pbw`.

If you're contributing, make sure `zsh`, `python3`, `clang`, `shfmt`, and `clang-format` are on your `PATH`. The build and QA wrapper calls `python3` directly, so make sure it resolves to Python 3.13 in the shell that runs it. On macOS, install the shell and C formatters with `brew install shfmt clang-format`. Enable the repository hooks with `zsh setup-git-hook.sh`.

## Install a local build

### Emulator Install

```sh
pebble install --emulator emery
```

Use `emery`, `flint`, `chalk`, `gabbro`, `aplite`, `diorite`, or `basalt` to select the emulator you want. The wrapper can build and install the same PBW:

```sh
./aag-build-qa.sh --build
./aag-build-qa.sh --install emery
```

To check the settings page on a running emulator, use `pebble emu-app-config`. See the [QA README](../qa/README.md) when you want to run a repeatable plan and review its screenshots.

### Watch Install

Enable Developer Connection in the Pebble mobile app and use the IP address it shows in place of `YOUR_PHONE_IP`:

```sh
pebble install --phone YOUR_PHONE_IP
```

Use `./aag-build-qa.sh --phone YOUR_PHONE_IP` to install through the wrapper.

### Emulator Recovery

If the emulator stops responding, stop it and try the install again. To clear saved emulator state as well, run:

```sh
pebble kill --force
pebble wipe
```

Use `./aag-build-qa.sh --kill emery` to stop a specific emulator through the wrapper. Use `./aag-build-qa.sh --nuclear` when you want to stop the emulators, wipe their state, and force a clean build.

## Work in VS Code

Open the repository folder after setup. Install the recommended extensions and enable the Microsoft Python and Python Debugger extensions. Use **Python: Select Interpreter** to pick `.venv/bin/python` if the workspace is using another interpreter.

Python formats on save. The YAPF extension calls `.venv/bin/yang` with `.style.yapf`, just as the npm formatter and pre-commit hook do. To lint the harness, run `uv run --locked ruff check tools/harness_py`.

Use **Testing** to browse the Python tests or **Debug harness unit tests** in **Run and Debug** to run the suite with breakpoints. The terminal command is `npm run test:harness`. All three discover tests in `tools/harness_py/unittests`.

For clangd, run `./aag-build-qa.sh --build-clean` to refresh `compile_commands.json`. The clean build gives clangd the include paths and compiler flags used by the build.

## Build logs and compiler data

### Pebble Tool SDK/Waf

Both build commands use the Pebble SDK toolchain. The wrapper hands the build to `ataglanceharness.py` and then to `PebbleAdapter.build()`. The adapter puts the active SDK's compiler first on `PATH` for Waf configure and build. That change is scoped to the Waf subprocesses.

A verbose wrapper build captures output in `build.log`. On failure the log includes the Python traceback, while the terminal shows the extracted compiler diagnostics. A normal wrapper build skips the verbose log.

`compilerdbgenerator.py` reads the Emery compiler commands from the verbose log and writes `compile_commands.json`. An incremental `--build-verbose` can succeed without compiling any files. Use `--build-clean` when you need a new compiler database.

## Publishing

Run `./aag-build-qa.sh --build` to produce both PBWs:

| File | Use |
| --- | --- |
| `build/at-a-glance.pbw` | Install locally. It includes the JavaScript source map. |
| `build/at-a-glance-publish.pbw` | Upload to the app store. `wscript` copies the original bundle and omits only `pebble-js-app.js.map`. |

`pebble logs` can still use the local `build/pebble-js-app.js.map`. Complete [release validation](Validation.md#release-validation) before uploading the publish PBW.
