# Runtime Architecture

This document maps _At A Glance's_ runtime execution, ownership, boundaries, and lifecycle. Live source defines current behavior.

## Adjacent

- [ProductInvariants](ProductInvariants.md) defines product properties the runtime must preserve across devices.

## Runtime responsibilities

### Interacting Layers

1. PKJS handles Clay events, gets weather and location, and orders delivery.
2. The Pebble platform (phone app, OS) supplies plugin weather and preferences when available, and owns heart-rate sampling.
3. The watch-face C replies to startup synchronization, applies received data, and drives the user interface.

### Responsibilities

| Responsibility | Owner | Role |
| --- | --- | --- |
| Pebble lifecycle | `ataglance.c` | Own the window, load settings, register callbacks, subscribe to services, and destroy the watch face on unload. |
| Communications | `ataglance_comms_handler.c` | Open AppMessage, handle inbox/outbox callbacks, reply to startup synchronization, save changed settings after runtime validation, and send the saved values back to Clay. |
| Message parsing | `ataglance_message_parser.c` | Convert tuples into typed event data and receipt/parse masks. |
| Runtime decisions | `watchface_runtime_boundary.c` | Validate and apply settings, build domain updates, and collect refresh and repaint requests. |
| Visual coordination | `watchface.c` | Own the live surface, manage feature lifecycles, select the active theme, and dispatch visual updates. |
| Element dispatch | `watchface_dispatcher.c` | Route data updates and redraw requests to corresponding elements that exist. |
| Geometry | `layout_architect.c` | Calculate the prepared surface from platform layout constants. |
| Style | `layout_stylist.c` | Map the active theme to a palette and select fonts for the layout. |
| Feature rendering | `time`, `date`, `battery`, `climate`, `steps`, and `bpm` modules | Own feature layers, source state, and rendering. |
| Chrome rendering | `watchface_chrome.c` | Own layers for location, the horizontal rule, and Bluetooth. Own location text and disconnect feedback. |

### Display terms

A stratum is a display region. Its text, icon, or progress components are substrata. A slot identifies an element in the watchface dispatch table.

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
                 -> prepare frames for the platform and saved battery orientation
                 -> resolve fonts for each role
                 -> create required slots and initialize climate day/night from local time
                 -> check the required slots, then attempt optional slots
                 -> apply the fixed palette or select the scheduled palette using climate day/night
                 -> watchface_refresh() draws the initial state of created slots
            -> register AppMessage callbacks
            -> initialize_inbox_outbox()
                 -> app_message_open(...) with bounded retries
            -> subscribe tick, battery, connection, and health services
            -> send one clock snapshot to the time and date slots
            -> apply the current Bluetooth connection state
```

If a required slot fails to initialize, `main_window_load()` removes the window and unload releases partial state.

### 2. Runtime event flow

```text
Pebble service callback or parsed AppMessage
  -> watchface_apply_received_data()
       -> validate settings and collect requested slots and flags
       -> prepare climate data and queue any one-shot Health overrides
       -> watchface_dispatch()
            -> apply requested updates for created slots with update handlers
            -> resolve theme and battery layout from the resulting state
            -> on repaint, publish the active palette and select all element slots
            -> watchface_refresh() runs each selected, created slot once
```

`WFElementUpdateFlag` records requested element slots and flags for temperature unit, orientation, and repaint. `WFElementCreationFlag` records successful creation. The dispatcher intersects each pass with created slots. A slot can have only a refresh handler, as the horizontal rule does.

| Callback | Event data and target |
| --- | --- |
| Clock | The callback supplies local time and captures the system's 12- or 24-hour preference in `event_context`. Minute changes target time. Day changes target date. Startup targets both with one snapshot. |
| Battery | The callback passes its charge state through `event_context`. The battery module copies it for redraw. |
| Bluetooth | The callback passes its connection boolean through `event_context`. Startup passes its initial service reading through the same handler. |
| Health | The callback passes its event type through `event_context`. A significant update targets both steps and BPM. Movement targets steps. Heart-rate updates target BPM. Other Health events request neither. |

The dispatch call consumes callback context synchronously. Time and date store formatted text during update and use it during refresh. Battery and climate render stored data. Steps and BPM read Health during refresh, using a queued one-shot override first when present. That refresh consumes the override.

A temperature-unit change redraws the stored climate reading. An orientation change recalculates the battery track and refreshes the battery and horizontal rule. The charging bolt and Bluetooth icon keep their startup frames.

### 3. Companion PKJS data flow

PKJS uses one queue for readiness, Clay saves, and weather updates from either source. Each operation reaches an acknowledgment or final failure before the next starts.

```text
PKJS ready
  -> queue SYNC=1
  -> C replies with SYNC=1 and current watch settings
  -> PKJS subscribes to weather/location and preferences/units when the Plugins API exists
  -> otherwise PKJS starts a single 30-minute polling loop
  -> PKJS copies the settings to Clay storage

Plugin weather callback
  -> enqueue the reading
  -> compare climate with the last acknowledged reading and send changes
  -> after climate is skipped, acknowledged, or out of retries, do the same for location
  -> advance the queue
```

### 4. Settings application and persistence

- The inbox handler parses settings and passes them to the runtime boundary.
- A change to the theme, battery placement, or step goal triggers a save. A successful save sends current settings to PKJS for the next Clay form. A failed save leaves live settings in effect.

[SettingsandConfiguration](SettingsandConfiguration.md#persistence) owns persistence details and rules for saving and restoring settings.

### 5. App teardown

```text
main_window_unload(window)
  -> unsubscribe tick and battery services
  -> deregister AppMessage callbacks
  -> unsubscribe connection service
  -> if health events were subscribed
       -> unsubscribe health events
       -> clear the subscription flag
  -> watchface_destroy()
       -> destroy date, time, battery, climate, and chrome modules
       -> destroy health modules that were created
       -> unload custom fonts after dependent layers are destroyed
       -> clear retained pointers, creation flags, and the prepared surface

deinit()
  -> window_destroy(s_window)
  -> set s_window to NULL
```

## Displaying information

The architect prepares a `WatchfaceSurface` from platform layout constants. `layout_blueprints.h` selects one of two size classes at compile time:

1. `full`: `gabbro`, `emery`.
2. `compact`: `aplite`, `flint`, `diorite`, `chalk`, `basalt`.

See the [source map](WatchfaceImplementationFlow.md#watch-face-product-implementation-map) for the layout and style delegates and [UserInterface](UserInterface.md) for current placement, palettes, typography, and screenshots.

### Stylist

- During creation, climate initializes day/night from the watch's local clock. A scheduled pair uses its light palette from 07:00 through 18:59 and its dark palette outside those hours. After applying a climate update, the watchface compares the previous and current day/night values. A change requests a repaint when a schedule is active.
- A theme setting change also requests a repaint. The watchface uses stored day/night to select the palette for a scheduled pair.
- A repaint sets the window background and publishes the active palette before refreshing created slots. Chrome shares one palette across its three elements.

## Capability Guards

- Treat platform and runtime capabilities as conditional and subject to change.
- Pebble platform, the watch face's manifest, permissions, and user preferences dictate capability availability.
- Conditional capabilities: `Color`, `health`, `watch shape`, `firmware capabilities`.
- Use SDK-Macros to test availability: `PBL_COLOR`, `PBL_BW`, `PBL_HEALTH`, `PBL_RECT`, `PBL_ROUND`, and `PBL_API_EXISTS()`.
- Confirm capability availability whenever information is accessed, transmitted, stored, and displayed.

### Climate-specific transport behavior

C applies climate and location independently. Temperature and condition must both parse for a complete climate update. The climate module validates their ranges before storing the reading. An incomplete or invalid update clears the previous reading and resets day/night to day. An event that carries neither temperature nor condition preserves the current climate state, even if it carries `IS_DAY`. [Climate packet contract and companion delivery](SettingsandConfiguration.md#weather-location-and-temperature-unit)

When temperature and condition are usable, a missing or malformed `IS_DAY` uses the watch's [local-hours fallback](RAID_LOG.md#local-hours-for-missing-or-malformed-daynight). The runtime passes `-1` to the climate module when `IS_DAY` is absent or fails to parse. The module also uses local hours for any parsed value other than `0` or `1`.

A location tuple targets Location even if its value fails to parse. Chrome keeps the stored label on a parse failure and stores `---` for a valid empty string. Refresh uses the unavailable text color only when the stored label is exactly `---`. A repaint without location data preserves that label.

## Element lifecycle

Time, date, battery, climate, Location, and the horizontal rule occupy six consecutive slots at the start of `UpdateSlotId`. The watchface checks the required-slot mask during creation. Dispatch routes updates and refreshes to created slots. The battery needs both its track and charging-bolt layers. Climate needs its text layers and can run without its condition icon. Bluetooth, steps, and BPM are optional.

The watchface owns the prepared surface. Each module creates and destroys its own layers and receives frames, fonts, and render inputs it uses.

The shared text renderer creates the full requested set of text layers before configuring any of them or attaching them to the parent. If setup stops partway, it destroys every layer created by the call, clears output pointers, and returns failure. This keeps a partial label out of the layer tree. [Text layer creation](../src/modules/substratum_renderer.c) · [Renderer regression tests](../tests/native/suites/renderer.c)

Slot handlers use borrowed context in static storage for a single synchronous pass. They must finish without re-entering dispatch so a nested pass cannot overwrite that context.

### Watchface chrome

Chrome owns Location, the horizontal rule, and the Bluetooth disconnect icon. Each has its own create and refresh path. Location and Bluetooth also have update paths. The watchface calls one shared chrome destroy on unload, including after partial startup. Teardown resets the Location label to `---` for the next creation.

A connection update sets icon visibility and pulses if it reports a disconnect. Bluetooth refresh only marks its layer dirty. Repaint therefore preserves connection visibility and cannot replay the pulse.

## Read Next

- [WatchfaceImplementationFlow](WatchfaceImplementationFlow.md) for implementation flow, source responsibilities, and interconnections.
- [SettingsandConfiguration](SettingsandConfiguration.md) for the settings catalog, Clay mapping, message-key contract, persistence, and validation obligations.
- [Validation](Validation.md) for manual checks, evidence review, and the release gate.
