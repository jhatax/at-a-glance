# Runtime Architecture

This document maps _At A Glance's_ runtime execution, ownership, boundaries, and lifecycle. Live source defines current behavior.

## Adjacent

- [ProductInvariants](ProductInvariants.md) defines the product properties the runtime must preserve across devices.

## Layers, Responsibilities, and Core Ideas

### Interacting Layers

1. PKJS handles Clay events, gets weather and location, and orders delivery.
2. The Pebble platform (phone app, OS) supplies plugin weather and preferences when available, and owns heart-rate sampling.
3. The watch-face C replies to startup synchronization, applies received data, and drives the user interface.

# Responsibilities

| Responsibility | Owner | Role |
| --- | --- | --- |
| Pebble lifecycle | `ataglance.c` | Own the window, load settings, register callbacks, subscribe to services, and cancel the startup sync retry timer on unload. |
| Communications | `ataglance_comms_handler.c` | Open AppMessage, handle inbox/outbox callbacks, reply to startup synchronization with bounded retries, and save persisted changes after runtime validation. |
| Message parsing | `ataglance_message_parser.c` | Convert tuples into typed event data and receipt/parse masks. |
| Runtime decisions | `watchface_runtime_boundary.c` | Validate and apply settings, build domain updates, and collect refresh and repaint requests. |
| Visual coordination | `watchface.c` | Own the live surface, manage feature lifecycles, select the active theme, and dispatch visual updates. |
| Geometry | `layout_architect.c` | Calculate the prepared surface from platform layout constants. |
| Style | `layout_stylist.c` | Map the active theme to a palette and select fonts for the layout. |
| Feature rendering | `time`, `date`, `battery`, `climate`, `steps`, and `bpm` modules | Own feature layers, source state, and rendering. Climate also owns location text. |

### Core Ideas

- The display uses tiles (strata). Each tile can contain icon, text, and progress channels (substrata).
- Service callbacks and AppMessage handlers pass event data through one runtime ingress: `watchface_apply_received_data()`.
- The runtime combines as many updates as possible to streamline updates and preserve battery life.
  - Theme setting changes and scheduled day/night transitions repaint the watch face.
  - Other data updates target the affected strata.
  - Repaints preserve source state when no replacement data arrives.

## Initialization and Runtime Flows

All supported devices follow these flows. Capability guards select services and optional features available on each platform.

### 1. Initialization flow

```text
ataglance.c
  -> window_create()
  -> window_set_window_handlers(...)
  -> window_stack_push(window, true)
       -> main_window_load(window)
            -> settings_load(&settings)
            -> watchface_create(window, &settings)
                 -> window_get_root_layer(window)
                 -> layout_watchface_prepare(width, height, is_battery_vertical, &surface)
                      -> memset(surface, 0, sizeof(*surface))
                      -> calculate frames from platform and full/compact layout constants
                 -> select the fixed theme or the light theme of a scheduled pair
                 -> watchface_load_and_apply_palette(theme)
                      -> layout_watchface_update_palette(&surface.style, theme)
                      -> window_set_background_color(...)
                 -> layout_watchface_initialize_fonts(...)
                 -> layout_watchface_load_custom_fonts(...)
                 -> feature_module_create(root, prepared surface strata...)
                 -> require date, time, battery, climate, and horizontal-rule strata to succeed
                 -> watchface_refresh(WATCHFACE_UPDATE_ALL_STRATA, &data)
                      -> data is a zeroed event; weather and location use initial source state
            -> register AppMessage callbacks
            -> app_message_open(...)
                 -> retry open with AppTimer only if opening fails
            -> subscribe tick, battery, connection, and health services
            -> refresh time and date from current system state
            -> apply the current Bluetooth connection state
```

If required strata fail to initialize, `main_window_load()` removes the window. Window unload calls `watchface_destroy()` to release partial module state.

### 2. Runtime event flow

```text

AppMessage inbox handler in ataglance_comms_handler.c
  -> build WatchfaceEventData
     -> parse WatchfaceEventData through ataglance_message_parser.c
  -> watchface_apply_received_data(&data, settings)
       -> apply_subscribed_service_updates(...)
            -> translate tick, battery, connection, and health callbacks into refresh masks
       -> apply_settings_data(...)
            -> apply temperature unit, theme, battery orientation, and step goal
            -> accumulate targeted refresh mask
            -> request climate text reformat when the temperature unit changes
            -> request repaint when the accepted theme changes
       -> apply_weather_data(...)
            -> mark current_climate.received when any weather tuple arrives
            -> mark current_climate.complete when all three weather fields parse
            -> request climate refresh when any weather field was received
       -> apply_location_data(...)
            -> request the location text refresh
       -> apply_oneshot_health_data(...)
            -> queue one-shot BPM/steps overrides
            -> request health refresh
       -> watchface_action_updates(refresh, &data)
            -> if climate arrived, update stored climate and day/night
            -> for a schedule, select the theme from stored day/night
            -> request repaint if a schedule is active and day/night changed
            -> if battery orientation changed, recalculate affected frames and request updates
            -> if repaint requested, apply the palette and select all strata for refresh
            -> if any updates are pending, call watchface_refresh() once
```

**Notes:**

- Runtime events from Pebble OS are handled by callbacks registered with Pebble OS.
- Runtime Updates are delivered as messages. High-level message categories:
  - **Control**: JS initiates `SYNC` at startup and C responds with a symmetrical `SYNC` to signal readiness for messages.
  - **Settings**: Fixed theme or scheduled pair, battery orientation, and step goal.
  - **User Preferences**: Temperature unit {Celsius, Farhenheit}.
  - **Weather**: Temperature, Weather Condition, and `is_day`.
  - **Location**: Current-location text from PKJS; an empty value renders `---`.
  - **QA-only one-shot Health**: Heart-rate and Steps overrides.

### 3. Companion PKJS data flow

PKJS uses one queue for readiness, Clay saves, and weather updates from either source. Messages are delivered in order.

```text
PKJS ready
  -> queue SYNC=1
  -> C replies with bounded retries
  -> PKJS subscribes to weather/location and preferences/units when the Plugins API exists
  -> otherwise PKJS starts a single 30-minute polling loop

Plugin weather callback
  -> enqueue the reading
  -> compare climate with the last acknowledged reading and send changes
  -> after climate is skipped, acknowledged, or out of retries, do the same for location
  -> advance the queue
```

### 4. Settings application and persistence

- The inbox handler parses settings and passes them to the runtime boundary.
- Settings (theme, battery bar placement, and steps goal when available) are persisted when the user changes them.
- A failed save leaves live settings in effect.

[SettingsandConfiguration](SettingsandConfiguration.md#persistence) owns persistence details and rules for saving & restoring settings.

### 5. App teardown

```text
main_window_unload(window)
  -> unsubscribe tick and battery services
  -> deregister AppMessage callbacks
  -> unsubscribe connection service
  -> if health events were subscribed
       -> unsubscribe health events
       -> clear the subscription flag
  -> cancel the active startup sync retry timer
  -> set the timer handle to NULL
  -> watchface_destroy()
       -> destroy date, time, battery, and climate modules
       -> destroy Bluetooth and horizontal-rule resources
       -> destroy health modules that were created
       -> unload custom fonts after dependent layers are destroyed
       -> clear retained pointers, lifecycle flags, and the prepared surface

deinit()
  -> window_destroy(s_window)
  -> set s_window to NULL
```

## Displaying information

The architect prepares a `WatchfaceSurface` from platform layout constants. `layout_blueprints.h` selects one of two size classes at compile time:

1. `full`: `gabbro`, `emery`.
2. `compact`: `aplite`, `flint`, `diorite`, `chalk`, `basalt`.

The surface is prepared as follows:

1. Layout initialization clears and prepares the caller-owned surface from scratch.
2. The architect calculates frames using platform and full/compact layout constants.
3. The stylist resolves palettes and fonts.
4. The watchface passes prepared frames, substrata, and fonts to feature modules for layer creation.

[UserInterface](UserInterface.md) records current placement, palettes, typography, and screenshots.

### Architect

- Owns geometry and compact/full classification.
- Resolves placement from the active platform's layout blueprint.

### Stylist

- `layout_watchface_update_palette()` maps a fixed theme to its palette. Font initialization and loading select fonts by role.
- Supplies the palette and fonts that modules use to resolve feature-specific styling.

**Runtime resolution of palettes and icon colors**

- The watchface applies the startup palette before creating the climate module. A scheduled pair starts in its light theme.
- On a climate update, the watchface compares day/night before and after the module applies the reading. A scheduled theme repaints on a day/night change, including a return to day when climate becomes unavailable.
- A theme setting can also request a repaint. The watchface uses stored day/night to select the palette for a scheduled pair on a theme-only repaint.
- A repaint sets the window background and sends the active palette to all created strata in one refresh.
- Bitmap recoloring requires palettized PNG resources.

## Capability Guards

- Treat platform and runtime capabilities as conditional and subject to change.
- Pebble platform, the watch face's manifest, permissions, and user preferences dictate capability availability.
- Conditional capabilities: `Color`, `health`, `watch shape`, `firmware capabilities`.
- Use SDK-Macros to test availability: `PBL_COLOR`, `PBL_BW`, `PBL_HEALTH`, `PBL_RECT`, `PBL_ROUND`, and `PBL_API_EXISTS()`.
- Confirm capability availability whenever information is accessed, transmitted, stored, and displayed.

### Climate-specific transport behavior

C applies climate and location independently. The runtime marks a climate packet complete when temperature, condition, and day/night all parse. The climate module checks their values before storing the reading. An incomplete or invalid climate packet clears the previous reading and resets day/night to day. A refresh without a climate packet preserves both the reading and day/night state. [Companion delivery](SettingsandConfiguration.md#weather-location-and-temperature-unit)

The climate module owns the location buffer and text layer. PKJS sends an empty location when a plugin reading has no name or polling cannot resolve one. An empty or malformed location tuple displays `---`. A repaint without a new location tuple preserves the label.

## Lifecycle Priorities

1. Evaluate architecture changes using embedded platform affordances and limits.
2. Build for security, usability, performance, code readability, and future maintenance.
3. Validate before confirming feature completion.
4. Use heap allocation only when required, pair allocations with cleanup, and clear released pointers.
5. Do not leave stale pointers, partial layer ownership, unmatched resource lifetimes, buffer overflows, or hidden failure branches.

## Modules

- Modules own their layers, update procs, source state, feature-specific colors, and destruction.
- `create()` APIs receive only the prepared substrata, frames, and fonts they need.
- `refresh()` APIs receive the current palette and narrow runtime payloads where needed.
- The watchface retains the full surface and style; modules consume their own geometry and palette inputs.
- Modules may expose a source-state setter when runtime ingress needs to update state before refresh.

Required strata are time, battery, date, climate, and the horizontal rule. All other strata are optional.

- Time and date require their text layers.
- Climate requires temperature and location text layers; its condition icon is optional.
- Battery requires its track and procedurally drawn charging-bolt layers.
- Horizontal rule requires its dedicated layer.
- Optional icons never gate required text updates.
- If a required stratum cannot be created, initialization fails and window unload releases partial state.

### Module: Reference Architecture

Feature modules follow the same lifecycle shape, though their rendering details can differ based on what they display.

#### Module creation flow

```text
watchface_create()
  -> module_create(root, prepared substrata, font or narrow geometry)
       -> validate required inputs
       -> create required Pebble layers and resources
       -> configure update procs, fonts, frames, alignment, and static layer state
       -> add created layers to the root layer
       -> retain only module-owned handles and source state
       -> return success only after required layer/resource creation succeeds
```

#### Runtime data flow

```text
service callback or AppMessage callback
  -> service adapter builds event data, or the message parser parses tuples
  -> watchface_runtime_boundary.c validates and interprets runtime facts
  -> optional module source-state setter
       -> module stores source state only
  -> watchface_action_updates() selects the theme and resolves the update mask
  -> watchface_refresh(mask, &data)
       -> module_refresh(active palette, narrow runtime inputs)
            -> read current source state or Pebble service state
            -> derive render text, icon, progress, and live colors locally
            -> update only module-owned layers
```

#### Module destroy flow

```text
watchface_destroy()
  -> module_destroy()
       -> destroy module-owned layers and resources
       -> clear retained handles
       -> clear queued one-shot or source state when needed
```

### Current module variants

- Climate applies incoming data to module-owned source state before palette selection. Climate refresh renders the stored reading using the active palette and temperature unit.
  - Repaints and unit changes preserve source state when no new data arrived.
- Text-only modules such as date and time own a text layer and refresh text from time/date state plus the active palette.
  - Time follows the watch’s system preference through `clock_is_24h_style()` on each time refresh.
- Multi-modal modules such as battery, BPM, and steps read `Pebble` service state during refresh.
  - Each module maps source state to text, progress, icon, and live colors.
- QA-only one-shot health setters queue a single source-state override.
  - One-shot updates receive priority over regular updates.
  - One-shot availability is cleared as soon as value is displayed.
  - One-shot information is overwritten during the next scheduled refresh.
- Module state is _reset_ during module and watch face teardown.

### Module <--> Runtime Boundary

The runtime aggregates data from OS-service subscriptions, user preferences, and PKJS updates:

- Valid settings input and module-owned data are prepared for dispatch.
- `watchface.c` dispatches targeted runtime data to affected modules without interpretation.
- `watchface.c` informs all modules of lifecycle events.

Each module owns geometry, palette, state, and display logic:

- State is private unless shared via explicit APIs.
- Module receives targeted data needed to appropriately inform the user.
- Data informs visual indicators { color, progress fill, icon, '---' } to increase information perception.
- Modules can reposition themselves based on user preference.
- Modules must respond to watch face lifecycle events.

## Read Next

- [WatchfaceImplementationFlow](WatchfaceImplementationFlow.md) for implementation flow, source responsibilities, and interconnections.
- [SettingsandConfiguration](SettingsandConfiguration.md) for the settings catalog, Clay mapping, message-key contract, persistence, and validation obligations.
- [Validation](Validation.md) for validation contract, evidence, and release profiles.
