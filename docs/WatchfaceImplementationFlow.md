# Watchface Implementation Flow

Use this map to find the source files and headers that implement the runtime responsibilities. [RuntimeArchitecture](RuntimeArchitecture.md) owns behavior and lifecycle; this document maps those contracts to files.

## Adjacent

- [RuntimeArchitecture](RuntimeArchitecture.md) for runtime ownership and boundaries.
- [UserInterface](UserInterface.md) for the implemented visual reference.
- [SettingsandConfiguration](SettingsandConfiguration.md) for settings transport and persistence.

## Read Next

- [Contributing](Contributing.md) for the contributor workflow around implementation changes.

## Feature and Documentation Organization

Paths below are relative to the repository root. `src/` contains runtime code, `resources/` contains fonts and images, and `docs/` contains the watchface documentation.

### Feature Source

```text
resources/
src/c/
src/modules/
src/pkjs/
package.json
wscript
```

### Documentation

```text
README.md
docs/
tests/native/README.md
qa/README.md
qa/docs/
```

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
|               - startup SYNC and saved interval restoration
|               - health gating and settings/control sends
|               - requestQ orders startup, settings, refreshes, and cached replay
|               - sendPayload wraps all PKJS sends with bounded retries
|               src/pkjs/weather_location.js
|               - cadence timer and PING probes
|               - queued refresh covers PING, acquisition, delivery, and scheduling
|               - cached replay checks and reads the cache when its turn starts
|               - changed-field and unavailable payloads
V               ────────────────────────────────────────────────────────────────────
wscript
- source globs -  JS bundle
- publish PBW copy without the JavaScript source map
- optional ATAGLANCE_DEBUG hook ──────────────────> watchface_debug.h
        |                                           - debug-gate normalization
        v <────────────    Pebble OS   ────────────>
        |
src/c/ataglance.c ────────────────────────────────> watchface.h
- Pebble app lifecycle adapter                     - public runtime ingress
- window ownership                                 - WatchfaceEventData
- settings load                                    - update masks
- service subscriptions                            - runtime-visible transport keys
- AppMessage callback registration
- startup sync retry-timer lifetime
- WatchfaceEventData dispatch
        |
        +-> ataglance_comms_handler.c
        |   - inbox/outbox callbacks and transport opening
        |   - startup sync replies/retries
        |   - changed-settings persistence and HR cadence side effects
        |       -> ataglance_message_parser.c
        |          - typed tuple conversion and received/parsed masks
        |
        v
watchface_runtime_boundary.c ─────────────────────> settings.h
- runtime event & message adapter                  - settings defaults
- settings mutation                                - persisted settings shape
- weather and location ingress application          - validation vocabulary
- one-shot health ingress application
- repaint-versus-refresh decision
        |
        v
watchface.c ──────────────────────────────────────> watchface_components.h
- WatchfaceSurface owner                           - display primitives
- layout/style delegation                          - substrata · strata
- module manager                                   - WatchfaceSurface vocabulary
- root-owned Bluetooth and horizontal-rule layers
- visual update dispatcher                        - large-display vocabulary
- create/destroy order
- repaint/refresh routing
- battery-orientation relayout dispatch
        |
        +─────────────────────────────────────────> watchface_layout.h
        |                                           - public layout facade
        +─────────────────────────────────────────> layout_surface.h
        |                                           - layout metric-pair types
        +─────────────────────────────────────────> layout_blueprints.h
        |                                           - platform constants and size classes
        +─────────────────────────────────────────> layout_style.h
        |                                           - visual vocabulary - fontbooks
        |                                           - color & text roles - palettes
        +───────────────+──────────────────────────+
                    |
                    v watch face visual delegates
        +───────────+──────────────────────────────+
        |                                          |
        v                                          v
layout_architect.c                         layout_stylist.c
- placement provider                       - palette resolution
- blueprint selection                      - font-role selection
- compact/full classification              - custom-font load/unload
- prepared-surface assembly                - display-mode styling
- orientation-specific battery placement
        |
        v
feature modules ─────────────────────────────────> module headers
     1. date.c                                     date.h
     2. time.c                                     time.h
     3. battery.c                                  battery.h
        - orientation-aware track rendering
     4. climate.c                                  climate.h
        - climate_glyphs.c                         - climate_glyphs.h
        - location text and source buffer
     5. steps.c                                    steps.h
     6. bpm.c                                      bpm.h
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

The shared PKJS request queue preserves settings-save and refresh order through send completion, including unavailable updates and cached replay. [SettingsandConfiguration](SettingsandConfiguration.md#pkjs-message-delivery) owns the ordering and delivery contract.

### Header groups

- Runtime contract: `watchface.h`, `settings.h`
- Watchface vocabulary: `watchface_components.h`, `watchface_layout.h`, `layout_surface.h`, `layout_blueprints.h`, `layout_style.h`
- Diagnostics: `watchface_debug.h`
- Module contracts: `date.h`, `time.h`, `battery.h`, `climate.h`, `climate_glyphs.h`, `steps.h`, `bpm.h`
- Private message adapter: `ataglance_comms_adapter.h`, `ataglance_message_parser.h`
- Shared helpers: `substratum_renderer.h`, `substratum_computations.h`, `helper.h`, `helper_computations.h`

**Notes**

1. Public and shared headers expose only the concepts cross-module callers need.
2. Feature module headers must not include `watchface_layout.h`.

### Core runtime relationship

```text
ataglance.c builds service events; the private message adapter parses AppMessage tuples
  -> watchface_runtime_boundary.c decides what changed
  -> watchface.c owns the live surface and dispatches create/repaint/refresh
  -> layout delegates prepare geometry and style
  -> feature modules own their Pebble layers and source state
```

## Debug Source Placement

The optional `ATAGLANCE_DEBUG=1` definition in `wscript` enables watchface diagnostics. Comment it out for normal builds.

- `src/modules/watchface_debug.h` **owns debug-gate normalization only**, with `wscript` as the build-time enable point.
- `wscript` owns the optional build-time define.
