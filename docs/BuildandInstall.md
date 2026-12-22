# Build and Install

Build _At A Glance_ from a fresh checkout and see it on Emery, the Pebble Time 2 emulator.

## Adjacent

- [Contributing](Contributing.md) for making and reviewing a change.
- [Validation](Validation.md) for choosing what to test before a change or release.

## Install Dependencies

- Install Node.js and Git
  - `/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"`
  - `brew install node libpng git`
- Follow [Pebble SDK instructions](https://developer.repebble.com/sdk/) for your operating system.
  - Install both the Pebble Tool and the SDK.
  - Run `pebble sdk list` to check that an SDK is installed and active.

## Building from Source

From the directory where you keep your projects, clone the repository, build the watch face, and install it on Emery:

```sh
git clone https://github.com/jhatax/at-a-glance.git
cd at-a-glance
npm ci
pebble build
pebble install --emulator emery
```

The Emery window should show _At A Glance_ with a clock, battery bar, and the date. Weather and location might show placeholders until data arrives.

**Notes**

1. When prepping for a new release, update `package.json`, then run `npm install --package-lock-only` to update the lock file.
2. `npm ci` installs JavaScript dependencies and build tools from `package-lock.json`. -> Run it again when that lockfile changes.
3. `pebble build` creates a regular `PBW` file and a **release-ready** `-release.PBW`. The emulator command above installs `build/at-a-glance.pbw`. More details under [Publishing](#publishing).

## Developer Setup

Once you can [run the watch face on Emery](#run-it-on-emery), run `uv sync --locked` from the repository root to set up the Python 3.13 environment in `.venv` and install Yang and Ruff. Run it again when `uv.lock` changes.

If you're contributing, make sure `zsh`, `python3`, `clang`, `shfmt`, and `clang-format` are on your `PATH`. The build and QA wrapper calls `python3` directly, so make sure it resolves to Python 3.13 in the shell that runs it. On macOS, install both shell and C formatters with `brew install shfmt clang-format`. Enable this repository’s Git hooks with `zsh setup-git-hook.sh`.

## Install a local build

### Emulator Install

Use the [first-run install command](#run-it-on-emery) with `emery`, `flint`, `chalk`, `gabbro`, `aplite`, `diorite`, or `basalt` to select an emulator. The wrapper installs `build/at-a-glance-publish.pbw`:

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

If the emulator stops responding, stop it and try the install again. Use the following commands when you also want to clear installed apps and saved state for every emulator in the active SDK.

```sh
pebble kill --force
pebble wipe
```

Use `./aag-build-qa.sh --kill emery` to stop Emery. Use `./aag-build-qa.sh --nuclear` to stop all emulators, wipe their state, and force a clean build.

## Working in VS Code

1. Open the repository folder after setup.
2. Install extensions from VS Code’s workspace recommendations. -> Starter list: `ms-python`, Python Debugger, `Ruff`, `shell-format`, `yapf`, `clang-format`, and `clangd`.
3. Use **Python: Select Interpreter** to pick `.venv/bin/python` if the workspace is using another interpreter.
4. The repo's settings file configures Python, C, H, JS to format on save.
5. The YAPF extension calls `.venv/bin/yang` with `.style.yapf`, just as the npm formatter and pre-commit hook do
6. To lint the harness, run `uv run --locked ruff check tools/harness_py`.

Use **Testing** to browse Python tests or **Debug harness unit tests** in **Run and Debug** to run the suite with breakpoints. See [QA harness test commands](../qa/README.md#add-a-plan-or-test-the-harness) to run the suite or a single case from the terminal.

For clangd, run `./aag-build-qa.sh --build-clean` to refresh `compile_commands.json`. The clean build gives clangd include paths and compiler flags from that build.

## Build logs and compiler data

### Pebble Tool SDK/Waf

All build commands use the Pebble SDK toolchain. When building with `aag-build-qa.sh`, the harness finds and positions the active Pebble SDK's compiler on `PATH` for just the sub-process that will execute the actual build. Switches available are:

1. Regular: `-b`, `--build`
2. Verbose: `-bv`, `--build-verbose` => build + `compile-commands.json` that enable IDE integration (symbol lookups, etc.)
3. Clean: `-bc`, `--build-clean` => cleans `/build`, runs a verbose build, generates `compile-commands.json`.

In addition to the automation harness, `compilerdbgenerator.py` is a core part of the build process. The tool reads Emery compiler commands from the verbose build log and writes `compile_commands.json` using the same SDK compiler as the build. Points to note:

- The tool includes existing C and header files under `src/`; it excludes unittest suites and QA folders.
- An incremental `--build-verbose` can succeed without compiling any files.
- Use `--build-clean` when you need a new compiler database.

## Publishing

Before building for upload, check that the root version in `package.json` and `package-lock.json` matches the intended release. Run `./aag-build-qa.sh --build-clean` to produce both PBWs.

| File | Use |
| --- | --- |
| `build/at-a-glance.pbw` | Local development bundle with the standalone JavaScript source map and Clay's embedded settings script and map. |
| `build/at-a-glance-publish.pbw` | Use for emulator installs through the Python harness, watch installs for release validation, and app store upload. `wscript` omits both source maps and minifies Clay's embedded settings script, then minifies the JavaScript bundle. |

Inspect `versionLabel` in the publish bundle and confirm it matches the intended release.

```sh
unzip -p build/at-a-glance-publish.pbw appinfo.json
```

`pebble logs` can still use the local `build/pebble-js-app.js.map`. Complete [release validation](Validation.md#release-validation-readiness-and-screenshots) before uploading the publish PBW.
