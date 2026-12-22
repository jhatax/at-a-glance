# At A Glance v2.0.0

This is a Pebble watch face inspired by cockpit instrumentation. It displays information with minimal interpretation. Time stays dominant. Icons identify. Numbers quantify. Lines show progress. Color communicates state.

The goal is a display that feels _precise, neutral, obvious, and available at a glance_ on all seven supported Pebble platforms.

## Getting Started

Install from the [Pebble App Store](https://apps.repebble.com/7727666da5c84c259b3a70b3).

To build from source, start with [Install Dependencies](docs/BuildandInstall.md#install-dependencies).

## Features

- Dominant time in 12H/24H format
- Fixed light and dark themes and automatic switching at Sunrise / Sunset on monochrome and color watches
- Weather, temperature, and location from the phone
- Date shown beside weather and temperature
- Battery progress bar with plugged-in bolt
- Bluetooth disconnect icon with a double pulse
- When Pebble Health is enabled and available:
  - Steps, progress, and configurable daily goal
  - Heart rate
- Settings page on the connected phone's `Pebble` app

## Screenshots

| Platform and theme | Vertical battery bar | Horizontal battery bar |
| :-- | :-: | :-: |
| Gabbro, Night in Oxford | <img src="docs/assets/screenshots/at-a-glance-gabbro-nightinoxford.png" alt="Gabbro, Night in Oxford, vertical battery bar" width="160"> | <img src="docs/assets/screenshots/at-a-glance-gabbro-nightinoxford-horizontal.png" alt="Gabbro, Night in Oxford, horizontal battery bar" width="160"> |
| Emery, Black on White | <img src="docs/assets/screenshots/at-a-glance-emery-blackonwhite.png" alt="Emery, Black on White, vertical battery bar" width="160"> | <img src="docs/assets/screenshots/at-a-glance-emery-blackonwhite-horizontal.png" alt="Emery, Black on White, horizontal battery bar" width="160"> |
| Chalk, Clear as Celeste | <img src="docs/assets/screenshots/at-a-glance-chalk-celeste.png" alt="Chalk, Clear as Celeste, vertical battery bar" width="160"> | <img src="docs/assets/screenshots/at-a-glance-chalk-celeste-horizontal.png" alt="Chalk, Clear as Celeste, horizontal battery bar" width="160"> |
| Flint, White on Black | <img src="docs/assets/screenshots/at-a-glance-flint-whiteonblack.png" alt="Flint, White on Black, vertical battery bar" width="130"> | <img src="docs/assets/screenshots/at-a-glance-flint-whiteonblack-horizontal.png" alt="Flint, White on Black, horizontal battery bar" width="130"> |

## What’s new in v2.0

**Improved Legibility.**

- Larger Cabin text is easier to read at watch size.
- The date reads like `Fri 18 DEC`.
- Sharper icons make changes in conditions easier to recognize.

**Light-Mode/Dark-Mode switch at Sunrise / Sunset, universally available.**

- Automatic light and dark themes work on every supported Pebble, including older models.
- The schedule uses weather and local time and runs independently of Pebble’s Dark Mode service.
- Color watches offer four fixed themes and three additional Light / Dark pairs beyond the default Black on White / White on Black pair.
- At startup and when a valid weather reading lacks usable day/night data, the watch uses local time. **07:00–18:59** counts as day. All other hours count as night.

**Weather on every supported Pebble: Plugins or Open-Meteo.**

- The 2.0 watch face uses the _Pebble Plugins API_ for weather, location, and temperature units when available.
- On phone apps without the Plugins API, the watch face checks Open-Meteo for weather on a 30-minute polling cycle. It looks up the place name in OpenStreetMap when there’s no cached name or when latitude or longitude has changed by at least 0.02° since the last lookup position. Allow location access in the Pebble app to use this fallback.

**Where available, more flexible step goals.**

- On Health-capable watches, you can choose a preset or enter a custom daily goal from 1 to 32,000 steps.

## Personalization Options

<table>
    <tbody>
      <tr>
        <td valign="top"><img src="docs/assets/screenshots/at-a-glance-settings.png" alt="At A Glance settings page" width="240" /></td>
        <td valign="top">
          <p>To configure the watch face, open <code>Settings</code> for <code>At A Glance</code> from the Pebble mobile app. The watch saves your theme choice and battery orientation. Health-capable watches also show and save the step goal.</p>
          <p>See <a href="docs/UserInterface.md#supported-themes">supported themes</a> for the fixed themes and Sunrise / Sunset pairs.</p>
        </td>
      </tr>
    </tbody>
</table>

## Build

The build produces a local bundle for testing and a publish bundle for the app store. See [Publishing](docs/BuildandInstall.md#publishing) for the two files and the release version check.

## Install

See [Install a local build](docs/BuildandInstall.md#install-a-local-build) to choose an emulator or install on a watch through Developer Connection. Follow [Config Page checks](docs/Validation.md#config-page) to open the settings form in an emulator.

## Read Next

- [User Interface](docs/UserInterface.md) for display modes, settings, and the comparison with v1.8.1.
- [Contributing](docs/Contributing.md) for the contributor workflow.

Use the [Documentation Ontology](docs/DocumentationOntology.md) to find the guide for a specific question.

## License

[MIT](LICENSE)
