# At A Glance

This is a Pebble watch face inspired by cockpit instrumentation. It displays information with minimal interpretation. Time stays dominant. Icons identify. Numbers quantify. Lines show progress. Color communicates state.

The goal is a display that feels _precise, neutral, obvious, and available at a glance_.

## Screenshots

|  |  |  |
| :-: | :-: | :-: |
| <b><img src="docs/assets/screenshots/at-a-glance-emery-blackonwhite.png" alt="Emery Black on White" width="160"><br>Emery: Black on White</b> | <b><img src="docs/assets/screenshots/at-a-glance-emery-whiteonblack.png" alt="Emery White on Black" width="160"><br>Emery: White on Black</b> | <b><img src="docs/assets/screenshots/at-a-glance-chalk-celeste.png" alt="Chalk Clear as Celeste" width="160"><br>Chalk: Clear as Celeste</b> |
| <b><img src="docs/assets/screenshots/at-a-glance-aplite-blackonwhite.png" alt="Aplite Black on White" width="130"><br>Aplite: Black on White</b> | <b><img src="docs/assets/screenshots/at-a-glance-flint-whiteonblack.png" alt="Flint White on Black" width="130"><br>Flint: White on Black</b> | <b><img src="docs/assets/screenshots/at-a-glance-gabbro-nightinoxford.png" alt="Gabbro Night in Oxford" width="160"><br>Gabbro: Night in Oxford</b> |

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
- Bluetooth discconnection status with a haptic nudge
- When Pebble Health is enabled and available:
  - Steps, progress, and configurable daily goal
  - Heart rate
- Settings page on the connected phone's `Pebble` app

## Personalization Options

To configure the watch face, open `Settings` for `At A Glance` from the Pebble mobile app. The watch saves your theme choice and battery orientation. Health-capable watches also save the step goal. See [User Interface](docs/UserInterface.md#supported-display-modes) for the theme choices.

The Pebble companion supplies weather, location, and temperature unit through its Plugins API. When the Plugins API is not available for any reason, weather and location are fetched by the phone from Open-Mateo's and OpenStreetMap's endpoints, respectively.

<img src="docs/assets/screenshots/at-a-glance-settings.png" alt="At A Glance settings page" width="320"/>

## Supported Platforms

All Pebble devices supported. Health features depend on Pebble platform support.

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
