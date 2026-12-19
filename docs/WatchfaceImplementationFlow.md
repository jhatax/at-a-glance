# Watchface Implementation Flow

Use this map to find source files and headers that implement watch face runtime responsibilities described in [RuntimeArchitecture](RuntimeArchitecture.md).

## Adjacent

- [RuntimeArchitecture](RuntimeArchitecture.md) for runtime ownership and boundaries.
- [UserInterface](UserInterface.md) for the implemented visual reference.
- [SettingsandConfiguration](SettingsandConfiguration.md) for settings transport and persistence.

## Watch Face Product Implementation Map

```text
────────────────────────────────────────────────────────────────────────────
Implementation / ownership                          Contracts / vocabulary
──────────────────────────                          ──────────────────────
package.json
        | - manifest - platforms - capabilities
        V - message keys - resources
+───────+───────+
|               |
|               src/pkjs/index.js ──────────────────> package.json message keys
|               - Clay bootstrap                    - generated message key symbols
|               - startup SYNC and Pebble plugin subscriptions
|               - health gating and Clay settings normalization, including theme pairs
|               - weather condition, day/night, and Celsius-tenths conversion
|               - requestQ orders sends and sendPayload handles retries
|               - acknowledgment updates climate, location, and unit state
V               ────────────────────────────────────────────────────────────────────
wscript
- source globs -  JS bundle
- creates local and publish PBWs
- optional ATAGLANCE_DEBUG hook ──────────────────> watchface_debug.h
        |                                           - debug-gate normalization
        v <────────────    Pebble OS   ────────────>
        |
src/c/ataglance.c ────────────────────────────────> watchface.h
- Pebble app lifecycle adapter                     - public runtime ingress
- window ownership                                 - WatchfaceEventData
- settings load                                    - slot IDs, update and creation flags
- service subscriptions                            - runtime-visible transport keys
- AppMessage callback registration
- startup sync retry-timer lifetime
- service callbacks supply snapshots or event types
        |
        |   ataglance_comms_handler.c (registered AppMessage callbacks)
        |   - inbox/outbox callbacks and transport opening
        |   - startup sync replies/retries
        |   - best-effort save after persisted settings change
        |       -> ataglance_message_parser.c
        |          - typed tuple conversion and received/parsed masks
        |
        +<-- inbox handler passes the parsed WatchfaceEventData
        |
        v   watchface_apply_received_data()
watchface_runtime_boundary.c ─────────────────────> settings.h
- runtime event & message adapter                  - settings defaults
- settings mutation                                - runtime settings shape
- weather and location ingress application          - validation vocabulary
- one-shot health ingress application
- requested slots and refresh flags
        |
        v   watchface_dispatch()
watchface.c ──────────────────────────────────────> watchface_components.h
- WatchfaceSurface owner                           - display primitives
- layout/style delegation                          - substrata · strata
- module manager                                   - WatchfaceSurface vocabulary
- update, theme/layout, and refresh order          - large-display vocabulary
- create/destroy order
- fixed or scheduled theme selection
- repaint/refresh routing
- battery-orientation relayout dispatch
        |
        +── watchface_dispatcher.c ───────────────> watchface_dispatcher.h
        |   - per-slot update and refresh table     - dispatch pass interfaces
        |
        +─────────────────────────────────────────> watchface_layout.h
        |                                           - public layout facade
        +─────────────────────────────────────────> layout_blueprints.h
        |                                           - platform constants and size classes
        +─────────────────────────────────────────> layout_style.h
        |                                           - visual vocabulary - fontbooks
        |                                           - themes, palettes, color & text roles
        +───────────────+──────────────────────────+
                    |
                    v watch face visual delegates
        +───────────+──────────────────────────────+
        |                                          |
        v                                          v
layout_architect.c                         layout_stylist.c
- prepares frames from platform constants  - fixed-theme palette lookup
- computes track and fixed bolt frames     - font selection by role
- relayout changes only the track frame   - shares loaded custom fonts by resource
                                           - unloads each custom font after layer teardown
        |
        v
feature modules ─────────────────────────────────> module headers
     1. date.c                                     date.h
     2. time.c                                     time.h
     3. battery.c                                  battery.h
        - derives the fill from track layer bounds and charge level
     4. climate.c                                  climate.h
        - climate_glyphs.c                         - climate_glyphs.h
        - weather and day/night source state
     5. steps.c                                    steps.h
     6. bpm.c                                      bpm.h
     7. watchface_chrome.c                          watchface_chrome.h
        - Location label and text layers
        - horizontal-rule layer and visibility
        - Bluetooth icon layer, bitmap, and pulse
        - shared palette and teardown
        +─────────────────────────────────────────+
        |
        v
substratum_renderer.c ───────────────────────────> substratum_renderer.h
- shared text/icon layer setup                     - renderer helper contract
- text updates                                     - color-role lookup
- glyph primitives                                 - small rendering helpers
        |
        v
helper_bmp_ops.c ────────────────────────────────> helper.h
- bitmap palette helpers                           - bitmap helper declarations
helper_computations.h
- shared value, range, and scaling macros
substratum_computations.c ───────────────────────> substratum_computations.h
- icon coordinate scaling and subframe calculations
────────────────────────────────────────────────────────────────────────────
```

The architect gives each text element an enclosing frame and a content width. The renderer creates two layers at that width and offsets the second layer by one pixel. The feature module owns both layers.

See [Publishing](BuildandInstall.md#publishing) for the contents and uses of each PBW.

## Feature and Documentation Organization

Paths below are relative to the repository root. Key root-level folders are: `src/`, `resources/`, `docs/`, `tests/`, `qa/`, `tools/`.

### Feature Source

```text
src/c/
src/modules/
src/pkjs/
resources/
package.json
package-lock.json
wscript
```

### Documentation

```text
README.md
docs/
qa/docs/
qa/README.md
tests/native/README.md
tests/js/README.md
```

### Header groups

- Runtime contract: `watchface.h`, `settings.h`
- Dispatch passes: `watchface_dispatcher.h`
- Watchface vocabulary: `watchface_components.h`, `watchface_layout.h`, `layout_blueprints.h`, `layout_style.h`
- Diagnostics: `watchface_debug.h`
- Module contracts: `date.h`, `time.h`, `battery.h`, `climate.h`, `climate_glyphs.h`, `steps.h`, `bpm.h`, `watchface_chrome.h`
- Private message adapter: `ataglance_comms_adapter.h`, `ataglance_message_parser.h`
- Shared helpers: `substratum_renderer.h`, `substratum_computations.h`, `helper.h`, `helper_computations.h`

**Notes**

1. Public and shared headers expose only concepts needed across modules.
2. Feature module headers must not include `watchface_layout.h`.

## Debug Source Placement

The optional `ATAGLANCE_DEBUG=1` definition in `wscript` enables watchface diagnostics. Comment it out for normal builds.

- `src/modules/watchface_debug.h` **owns debug-gate normalization only**, with `wscript` as the build-time enable point.
- `wscript` owns the optional build-time define.

### QA Source

```text
qa/plans/
tests/native/
tests/js/
```

#### Harnesses and Supporting Automation

```text
tools/harness_shell/
tools/harness_py/
```

## Read Next

- [Contributing](Contributing.md) for the contributor workflow around implementation changes.
- [Native C tests](../tests/native/README.md) for running, debugging, and extending core C coverage.
- [JS tests](../tests/js/README.md) for running, debugging, and extending core JS coverage.
- [QA README](../qa/README.md) for the harness dedicated to builds, emulated `Pebble` QA operation, and viewing QA artifacts.
