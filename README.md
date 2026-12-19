# At A Glance v2.0.0

This is a Pebble watch face inspired by cockpit instrumentation. It displays information with minimal interpretation. Time stays dominant. Icons identify. Numbers quantify. Lines show progress. Color communicates state.

The goal is a display that feels _precise, neutral, obvious, and available at a glance_.

## What’s new since v1.8.1

- **A bolder clock.** Two text layers offset by a single pixel give the time more weight. Larger secondary text makes the date, temperature, steps, heart rate, and location easier to read at watch size.
- **A cleaner layout.** Temperature, the weather icon, and the date share one row. The date reads like `Fri 18 DEC`, with the place name centered below. The battery track has been refined for both orientations, with a sharper charging bolt and a centered rule when the track sits at the edge.
- **Sunrise / Sunset, universally available.** Automatic light and dark themes work on every supported Pebble, including older models. The schedule uses weather and local time and runs independently of Pebble’s Dark Mode service. Color watches let you pick both themes. If day/night data is missing, **07:00–18:59 local time** counts as day.
- **Weather on every supported Pebble.** The 2.0 watch face uses the Pebble Plugins API for weather, location, and temperature units when available. Older phone apps poll Open-Meteo for weather every 30 minutes and use OpenStreetMap for place names.
- **More flexible step goals.** On Health-capable watches, choose a preset or enter a custom daily goal from 1 to 32,000 steps.

## Screenshots

| Platform and theme | Vertical battery bar | Horizontal battery bar |
| :-- | :-: | :-: |
| Gabbro, Night in Oxford | <img src="docs/assets/screenshots/at-a-glance-gabbro-nightinoxford.png" alt="Gabbro, Night in Oxford, vertical battery bar" width="160"> | <img src="docs/assets/screenshots/at-a-glance-gabbro-nightinoxford-horizontal.png" alt="Gabbro, Night in Oxford, horizontal battery bar" width="160"> |
| Emery, Black on White | <img src="docs/assets/screenshots/at-a-glance-emery-blackonwhite.png" alt="Emery, Black on White, vertical battery bar" width="160"> | <img src="docs/assets/screenshots/at-a-glance-emery-blackonwhite-horizontal.png" alt="Emery, Black on White, horizontal battery bar" width="160"> |
| Chalk, Clear as Celeste | <img src="docs/assets/screenshots/at-a-glance-chalk-celeste.png" alt="Chalk, Clear as Celeste, vertical battery bar" width="160"> | <img src="docs/assets/screenshots/at-a-glance-chalk-celeste-horizontal.png" alt="Chalk, Clear as Celeste, horizontal battery bar" width="160"> |
| Flint, White on Black | <img src="docs/assets/screenshots/at-a-glance-flint-whiteonblack.png" alt="Flint, White on Black, vertical battery bar" width="130"> | <img src="docs/assets/screenshots/at-a-glance-flint-whiteonblack-horizontal.png" alt="Flint, White on Black, horizontal battery bar" width="130"> |

## Installation

Install from the [Pebble App Store](https://apps.repebble.com/7727666da5c84c259b3a70b3).

To build from source, clone the repository and follow [Build](#build):

```sh
git clone https://github.com/jhatax/at-a-glance.git
cd at-a-glance
```

## Features

- Dominant time in 12H/24H format
- Fixed and Sunrise / Sunset themes for monochrome and color devices
- Weather, temperature, and location from the phone
- Date shown beside weather and temperature
- Battery progress bar with plugged-in bolt
- Bluetooth disconnect icon with a double pulse
- When Pebble Health is enabled and available:
  - Steps, progress, and configurable daily goal
  - Heart rate
- Settings page on the connected phone's `Pebble` app

## Personalization Options

To configure the watch face, open `Settings` for `At A Glance` from the Pebble mobile app. The watch saves your theme choice and battery orientation. Health-capable watches also save the step goal. See [User Interface](docs/UserInterface.md#supported-display-modes) for available themes.

<img src="docs/assets/screenshots/at-a-glance-settings.png" alt="At A Glance settings page" width="320"/>

## Supported Platforms

Supports all seven Pebble platforms. Additional palettes require a color display. Steps and heart rate require Pebble Health.

## Build

Prerequisites:

- [Pebble SDK](https://developer.repebble.com/sdk/)
- Node.js for PebbleKit JS dependencies

Once `Node.js` and the `Pebble SDK` are installed, run these commands from the repository root:

```sh
npm ci
pebble build
```

The build creates `build/at-a-glance.pbw`, which you can install on a watch or emulator. If you're here to make changes, follow the [developer setup](docs/BuildandInstall.md#developer-setup) for Python tooling, VS Code, and Git hooks.

## Install

Install a local build on a watch:

```sh
pebble install --phone YOUR_PHONE_IP
```

`YOUR_PHONE_IP` is the Developer Connection Server IP shown by the Pebble mobile app.

Install on an emulator after building:

```sh
# Pebble Time 2, color, 200x228
pebble install --emulator emery

# Pebble 2 Duo, black and white, 144x168
pebble install --emulator flint

# Pebble Time Round, 180x180
pebble install --emulator chalk

# Pebble Round 2, 260x260
pebble install --emulator gabbro
```

To test the config page in an emulator:

```sh
pebble emu-app-config
```

## Read Next

- [Build and Install](docs/BuildandInstall.md) for developer setup, installation, and publishing.
- [Contributing](docs/Contributing.md) for the contributor workflow.

The repository includes `qa/` for the harness, `qa/plans/` for named plans, and `qa/qa-runs/` for local validation evidence.

## License

[MIT](LICENSE)
