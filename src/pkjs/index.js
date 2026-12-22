// Clay stuff
var Clay = require('@rebble/clay');
var clayConfig = require('./config.json');
var messageKeys = require('message_keys');
var createRefreshController = require('./weather_location').createRefreshController;
var areEqualObjects = require('./weather_location').areEqualObjects;
var useWallClockForIsDay = require('./weather_location').useWallClockForIsDay;
const watch_aplite = {
  platform: 'aplite',
  model: '',
  language: '',
  firmware: { major: 0, minor: 0, patch: 0, suffix: '' },
};
var watch =
  typeof Pebble.getActiveWatchInfo === 'function' ? Pebble.getActiveWatchInfo() : watch_aplite;
watch = watch ? watch : watch_aplite;

const STEPS_GOAL_MIN = 1;
const STEPS_GOAL_DEFAULT = 10000;
const STEPS_GOAL_MAX = 32000;

// Message delivery robustness
const APP_MESSAGE_RETRY_DELAY_MS = 1 * 1000;
const APP_MESSAGE_MAX_ATTEMPTS = 4;

// THEME constants, kept in sync with layout_style.h
const THEME_MIXED_BW_WB = 5;
const THEME_DEFAULT = 1;

var clay = new Clay(clayConfig, configureClayThemes, { autoHandleEvents: false });

class MessageQueue {
  constructor() {
    this.Q = Promise.resolve();
  }

  enqueue(visitItem) {
    this.Q = this.Q.then(() => {
      return visitItem();
    });
    return this.Q;
  }
}

var requestQ = new MessageQueue();
var startUpdateLoop = null;

function sendPayload(message) {
  if (!message || !message.payload) {
    message.failure();
    return;
  }

  if (!message.attempts || isNaN(parseInt(message.attempts))) {
    message.attempts = 0;
  }
  if (!message.maxAttempts || isNaN(parseInt(message.maxAttempts))) {
    message.maxAttempts = APP_MESSAGE_MAX_ATTEMPTS;
  }
  ++message.attempts;
  Pebble.sendAppMessage(message.payload, message.success, (e) => {
    if (message.attempts < message.maxAttempts) {
      setTimeout(() => sendPayload(message), APP_MESSAGE_RETRY_DELAY_MS * message.attempts);
    } else if (message.failure && typeof message.failure === 'function') {
      message.failure(e);
    }
  });
}

function supportsHealth() {
  if (!watch.firmware) {
    return false;
  }

  var firmware = watch.firmware;

  return (
    watch.platform !== 'aplite' &&
    (firmware.major > 3 || (firmware.major === 3 && firmware.minor >= 8))
  );
}

function clampStepsGoal(goal) {
  return typeof goal === 'number'
    ? goal < STEPS_GOAL_MIN
      ? STEPS_GOAL_MIN
      : goal > STEPS_GOAL_MAX
        ? STEPS_GOAL_MAX
        : goal
    : STEPS_GOAL_DEFAULT;
}

function calculateStepsGoal(settings) {
  return settings
    ? clampStepsGoal(
        settings[messageKeys.STEPS_GOAL_CUSTOM]
          ? settings[messageKeys.STEPS_GOAL_CUSTOM]
          : settings[messageKeys.STEPS_GOAL_PRESET]
      )
    : STEPS_GOAL_DEFAULT;
}

Pebble.addEventListener('showConfiguration', () => {
  clay.meta.activeWatchInfo = watch;
  // The watch must be able to save and apply these settings before Clay offers them.
  clay.meta.userData.followPebbleAvailable = ['THEME_MIXED', 'LIGHT_THEME', 'DARK_THEME'].every(
    (key) => Number.isInteger(messageKeys[key])
  );
  Pebble.openURL(clay.generateUrl());
});

Pebble.addEventListener('appmessage', (env) => {
  if (env && env.payload) {
    let val = env.payload.SYNC;
    if (typeof val === 'number' && val === 1) {
      if (typeof Pebble.subscribeToSource === 'function') {
        subscribeToTemperatureUnit();
        subscribeToWeatherLocation();
      } else {
        if (!startUpdateLoop) startUpdateLoop = createRefreshController(requestQ, sendPayload);
        if (typeof startUpdateLoop === 'function') startUpdateLoop();
      }
    }
    var claySettings = {};
    try {
      let stored = localStorage.getItem('clay-settings');
      if (stored) {
        claySettings = JSON.parse(stored);
      }
      let updated = false;

      val = env.payload.THEME;
      if (typeof val === 'number') {
        claySettings['THEME'] = val;
        claySettings['THEME_MIXED'] = false;
        claySettings['LIGHT_THEME'] = '';
        claySettings['DARK_THEME'] = '';
        updated = true;
      } else {
        val = env.payload.THEME_MIXED;
        if (typeof val === 'number') {
          let light = env.payload.LIGHT_THEME;
          let dark = env.payload.DARK_THEME;
          if (typeof light === 'number' && typeof dark === 'number') {
            claySettings['THEME_MIXED'] = true;
            claySettings['LIGHT_THEME'] = light;
            claySettings['DARK_THEME'] = dark;
            claySettings['THEME'] = '';
            updated = true;
          }
        }
      }
      val = env.payload.BATTERY_ORIENTATION;
      if (typeof val === 'number') {
        claySettings['BATTERY_ORIENTATION'] = val;
        updated = true;
      }
      val = env.payload.STEPS_GOAL;
      if (typeof val === 'number') {
        if ([4000, 6000, 8000, 10000, 12000, 15000, 20000].includes(val)) {
          claySettings['STEPS_GOAL_PRESET'] = val;
          claySettings['STEPS_GOAL_CUSTOM'] = '';
          updated = true;
        } else {
          claySettings['STEPS_GOAL_CUSTOM'] = val;
          claySettings['STEPS_GOAL_PRESET'] = '';
          updated = true;
        }
      }
      // Write back to localStorage so Clay picks it up on next 'showConfiguration'
      if (updated) {
        localStorage.setItem('clay-settings', JSON.stringify(claySettings));
      }
    } catch (_) {}
  }
});

Pebble.addEventListener('webviewclosed', (env) => {
  if (!env || !env.response) {
    return;
  }

  // Retrieves settings as a dictionary with message_keys
  // Ready to send via Pebble's app message to the watch face
  // so, messageKeys.KEY_NAME
  var dict = clay.getSettings(env.response);

  if (dict) {
    if (supportsHealth()) {
      dict[messageKeys.STEPS_GOAL] = calculateStepsGoal(dict);
    } else {
      delete dict[messageKeys.STEPS_GOAL];
      delete dict[messageKeys.HR_SAMPLE_MINUTES];
    }
    // Always delete these keys
    delete dict[messageKeys.STEPS_GOAL_PRESET];
    delete dict[messageKeys.STEPS_GOAL_CUSTOM];

    if (dict[messageKeys.THEME_MIXED]) {
      // For a scheduled theme switch, LIGHT_THEME and DARK_THEME are only set for color devices.
      // For Monochrome, there is only one theme, THEME_MIXED_BW_WB.
      if (dict[messageKeys.DARK_THEME] && dict[messageKeys.LIGHT_THEME]) {
        let dt = dict[messageKeys.DARK_THEME];
        let lt = dict[messageKeys.LIGHT_THEME];
        // if these are numbers
        if (
          typeof dt === 'number' &&
          typeof lt === 'number' &&
          Number.isFinite(dt) &&
          Number.isFinite(lt)
        )
          dict[messageKeys.THEME] = lt | dt;
      } else dict[messageKeys.THEME] = THEME_MIXED_BW_WB;
      // For Monochrome devices
    }

    delete dict[messageKeys.THEME_MIXED];
    delete dict[messageKeys.DARK_THEME];
    delete dict[messageKeys.LIGHT_THEME];

    if (dict[messageKeys.THEME] !== undefined) {
      const theme = dict[messageKeys.THEME];
      dict[messageKeys.THEME] = typeof theme === 'number' ? theme : THEME_DEFAULT;
    }

    if (dict[messageKeys.BATTERY_ORIENTATION] !== undefined) {
      const batt_or = dict[messageKeys.BATTERY_ORIENTATION];
      dict[messageKeys.BATTERY_ORIENTATION] =
        1 === batt_or || 0 === batt_or
          ? batt_or
          : ['chalk', 'gabbro'].includes(watch.platform)
            ? 1
            : 0;
    }

    requestQ.enqueue(() => {
      return new Promise((resolve) =>
        sendPayload({ payload: dict, success: resolve, failure: resolve })
      );
    });
  }
});

Pebble.addEventListener('ready', () =>
  requestQ.enqueue(() => {
    return new Promise((resolve) =>
      sendPayload({ payload: { SYNC: 1 }, success: resolve, failure: resolve })
    );
  })
);

function calculateIsDay(properties) {
  if (!properties) return -1;
  var sr_ts = properties && properties.sunrise && properties.sunrise.timestamp;
  var ss_ts = properties && properties.sunset && properties.sunset.timestamp;
  var sr_secs = null;
  var ss_secs = null;
  if (sr_ts && sr_ts.value && typeof sr_ts.value === 'number' && Number.isFinite(sr_ts.value)) {
    sr_secs = sr_ts.value;
  } else {
    sr_secs =
      properties.daily_sunrise &&
      properties.daily_sunrise.series &&
      properties.daily_sunrise.series.timestamp &&
      properties.daily_sunrise.series.timestamp.values &&
      properties.daily_sunrise.series.timestamp.values[0];
    sr_secs = typeof sr_secs === 'number' ? sr_secs : undefined;
  }
  if (ss_ts && ss_ts.value && typeof ss_ts.value === 'number' && Number.isFinite(ss_ts.value)) {
    ss_secs = ss_ts.value;
  } else {
    ss_secs =
      properties.daily_sunset &&
      properties.daily_sunset.series &&
      properties.daily_sunset.series.timestamp &&
      properties.daily_sunset.series.timestamp.values &&
      properties.daily_sunset.series.timestamp.values[0];
    ss_secs = typeof ss_secs === 'number' ? ss_secs : undefined;
  }

  if (!Number.isFinite(sr_secs) || !Number.isFinite(ss_secs) || sr_secs >= ss_secs) {
    // We couldn't find sunrise, sunset data; use 7pm to 7am as a proxy.
    return useWallClockForIsDay();
  } else {
    const nowSeconds = Date.now() / 1000;
    return nowSeconds >= sr_secs && nowSeconds < ss_secs ? 1 : 0;
  }
}

function mapWeatherCondition(conditionCode) {
  const text = conditionCode && (conditionCode.longText || conditionCode.shortText);
  switch (text && text.text) {
    case 'sun':
      return 0;
    case 'partly_cloudy':
      return 2;
    case 'cloudy':
      return 3;
    case 'light_rain':
      return 61;
    case 'heavy_rain':
      return 65;
    case 'light_snow':
      return 71;
    case 'heavy_snow':
      return 75;
    case 'rain_and_snow':
      return 66;
    default:
      return -1;
  }
}

let weatherSubscription = null;
let temperatureUnitSubscription = null;
// A number tracks the initial fallback. A string tracks the last Pebble preference.
/** @type {number | '°F' | '°C'} */
let previousUnit = -1;

const WEATHER_TEMP_MAX_CELSIUS_TENTHS = 1600;
const WEATHER_TEMP_MIN_CELSIUS_TENTHS = -1600;
const WEATHER_TEMP_INVALID_CELSIUS_TENTHS = 1601;

function deriveCelsiusTenths(temp) {
  if (
    temp &&
    temp.numericValue &&
    temp.numericValue.unit &&
    Number.isFinite(temp.numericValue.value)
  ) {
    var unit = temp.numericValue.unit;
    if (unit !== '°F' && unit !== '°C') {
      return WEATHER_TEMP_INVALID_CELSIUS_TENTHS;
    }
    var isFarhenheit = unit === '°F';
    var tenths = temp.numericValue.value * 10;
    if (isFarhenheit) {
      // Convert farhenheit tenths to celsius
      tenths = ((temp.numericValue.value - 32) * 50) / 9;
    }
    tenths = Math.sign(tenths) * Math.round(Math.abs(tenths));
    if (tenths >= WEATHER_TEMP_MIN_CELSIUS_TENTHS && tenths <= WEATHER_TEMP_MAX_CELSIUS_TENTHS) {
      return tenths;
    } else {
      return WEATHER_TEMP_INVALID_CELSIUS_TENTHS;
    }
  } else {
    return WEATHER_TEMP_INVALID_CELSIUS_TENTHS;
  }
}

let prevClimate = {};
let prevLocation = null;

function sendClimatePayload(properties) {
  return new Promise((resolve) => {
    if (!properties) {
      resolve();
      return;
    }
    // Temperature, and condition need to be valid
    var climate = {};
    var returned = deriveCelsiusTenths(properties.temperature);
    var climate_valid = WEATHER_TEMP_INVALID_CELSIUS_TENTHS != returned;
    if (climate_valid) {
      climate.TEMPERATURE = returned;
      returned = mapWeatherCondition(properties.condition_code);
      climate_valid = -1 != returned;
    }
    if (climate_valid) {
      climate.WEATHER_CONDITION = returned;
      climate.IS_DAY = calculateIsDay(properties);
      climate_valid = !areEqualObjects(climate, prevClimate);
    }
    if (climate_valid && 3 == Object.keys(climate).length) {
      if (previousUnit == -1) {
        // Send product default of Farhenheit until the user's preference is sent
        climate.TEMP_UNIT = 0;
      }
      sendPayload({
        payload: climate,
        success: () => {
          if (-1 == previousUnit) {
            // The TEMP_UNIT was added to the payload because there isn't a default
            previousUnit = climate.TEMP_UNIT;
          }
          delete climate.TEMP_UNIT;
          prevClimate = Object.assign({}, climate);
          resolve();
        },
        failure: resolve,
      });
    } else resolve();
  });
}

function sendLocationPayload(properties) {
  return new Promise((resolve) => {
    if (!properties) {
      resolve();
      return;
    }
    var location = ((properties.name || {}).shortText || {}).text;
    // If name, shortText, or text haven't been specified, the value will be undefined
    location = typeof location === 'string' ? location.trim().toUpperCase() : '';
    if (location !== prevLocation) {
      sendPayload({
        payload: { MAYBE_CURRENT_LOCATION: location },
        success: () => {
          prevLocation = location !== prevLocation ? location : prevLocation;
          resolve();
        },
        failure: resolve,
      });
    } else resolve();
  });
}

function subscribeToWeatherLocation() {
  if (!weatherSubscription) {
    weatherSubscription = Pebble.subscribeToSource({
      category: 'weather',
      item: 'location',
      limit: 1,
      onData: (packet) =>
        requestQ.enqueue(() => {
          if (packet && packet.instances && packet.instances.length > 0) {
            const properties = packet.instances[0].properties;
            if (properties) {
              return sendClimatePayload(properties)
                .then(() => sendLocationPayload(properties))
                .catch(() => null);
            }
          }
        }),
      onError: (_) => null,
    });
  }
}

function subscribeToTemperatureUnit() {
  if (!temperatureUnitSubscription) {
    temperatureUnitSubscription = Pebble.subscribeToSource({
      category: 'preferences',
      item: 'units',
      properties: ['temperature'],
      onData: ({ instances = [] }) =>
        requestQ.enqueue(() => {
          const temperature = ((instances[0] || {}).properties || {}).temperature;
          const unit = temperature && temperature.shortText && temperature.shortText.text;
          if (unit !== '°F' && unit !== '°C') {
            return;
          }

          const payload = { TEMP_UNIT: unit === '°F' ? 0 : 1 };
          if (unit === previousUnit) return;
          return new Promise((resolve) =>
            sendPayload({
              payload,
              success: () => {
                previousUnit = unit;
                resolve();
              },
              failure: resolve,
            })
          );
        }),
      onError: (_) => null,
    });
  }
}

function configureClayThemes() {
  var clayConfig = this;

  if (!clayConfig.meta.userData.followPebbleAvailable) {
    clayConfig.on(clayConfig.EVENTS.BEFORE_BUILD, function () {
      clayConfig.config.forEach(function (section) {
        if (section.type === 'section') {
          section.items = section.items.filter(function (item) {
            return item.group !== 'followPebble';
          });
        }
      });
    });
    return;
  }

  clayConfig.on(clayConfig.EVENTS.AFTER_BUILD, function () {
    var followPebble = clayConfig.getItemByMessageKey('THEME_MIXED');
    var fixedTheme = clayConfig.getItemByMessageKey('THEME');
    var lightTheme = clayConfig.getItemByMessageKey('LIGHT_THEME');
    var darkTheme = clayConfig.getItemByMessageKey('DARK_THEME');

    function updateVisibility() {
      if (followPebble.get()) {
        fixedTheme.hide();
        if (lightTheme) lightTheme.show();
        if (darkTheme) darkTheme.show();
      } else {
        fixedTheme.show();
        if (lightTheme) lightTheme.hide();
        if (darkTheme) darkTheme.hide();
      }
    }

    followPebble.on('change', updateVisibility);
    updateVisibility();
  });
}
