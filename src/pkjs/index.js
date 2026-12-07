// Clay stuff
var Clay = require('@rebble/clay');
var clayConfig = require('./config.json');
var messageKeys = require('message_keys');

const STEPS_GOAL_MIN = 4000;
const STEPS_GOAL_DEFAULT = 10000;
const STEPS_GOAL_MAX = 32000;

// Message delivery robustness
const APP_MESSAGE_RETRY_DELAY_MS = 1 * 1000;
const APP_MESSAGE_MAX_ATTEMPTS = 4;

var clay = new Clay(clayConfig, null, { autoHandleEvents: false });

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
  var watch = Pebble.getActiveWatchInfo ? Pebble.getActiveWatchInfo() : null;

  if (!watch || !watch.firmware) {
    return false;
  }

  var firmware = watch.firmware;

  return (
    watch.platform !== 'aplite' &&
    (firmware.major > 3 || (firmware.major === 3 && firmware.minor >= 8))
  );
}

function clampStepsGoal(goal) {
  if (goal < STEPS_GOAL_MIN) {
    return STEPS_GOAL_MIN;
  }
  if (goal > STEPS_GOAL_MAX) {
    return STEPS_GOAL_MAX;
  }
  return goal;
}

function calculateStepsGoal(settings) {
  var goal = STEPS_GOAL_DEFAULT;
  if (settings) {
    var presetGoal = parseInt(settings[messageKeys.STEPS_GOAL_PRESET], 10);
    var customGoal = parseInt(settings[messageKeys.STEPS_GOAL_CUSTOM], 10);

    if (!isNaN(customGoal)) {
      goal = clampStepsGoal(customGoal);
    } else if (!isNaN(presetGoal)) {
      goal = clampStepsGoal(presetGoal);
    }
  }

  return goal;
}

Pebble.addEventListener('showConfiguration', () => Pebble.openURL(clay.generateUrl()));

Pebble.addEventListener('appmessage', (env) => {
  if (env && env.payload && env.payload.SYNC === 1) {
    subscribeToTemperatureUnit();
    subscribeToWeatherLocation();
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

  if (supportsHealth()) {
    dict[messageKeys.STEPS_GOAL] = calculateStepsGoal(dict);
  } else {
    delete dict[messageKeys.STEPS_GOAL];
    delete dict[messageKeys.HR_SAMPLE_MINUTES];
  }
  // Always delete these keys
  delete dict[messageKeys.STEPS_GOAL_PRESET];
  delete dict[messageKeys.STEPS_GOAL_CUSTOM];
  requestQ.enqueue(() => {
    return new Promise((resolve) =>
      sendPayload({ payload: dict, success: resolve, failure: resolve })
    );
  });
});

Pebble.addEventListener('ready', () =>
  requestQ.enqueue(() => {
    return new Promise((resolve) =>
      sendPayload({ payload: { SYNC: 1 }, success: resolve, failure: resolve })
    );
  })
);

function calculateIsDay(sunrise, sunset) {
  const sunriseSeconds = sunrise && sunrise.timestamp && sunrise.timestamp.value;
  const sunsetSeconds = sunset && sunset.timestamp && sunset.timestamp.value;
  if (
    !Number.isFinite(sunriseSeconds) ||
    !Number.isFinite(sunsetSeconds) ||
    sunriseSeconds >= sunsetSeconds
  ) {
    // If a value can't be discerned, show logos for "night"
    return 0;
  }

  const nowSeconds = Date.now() / 1000;
  return nowSeconds >= sunriseSeconds && nowSeconds < sunsetSeconds ? 1 : 0;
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

function areEqualObjects(objA, objB) {
  if (!objA || !objB || typeof objA !== 'object' || typeof objB !== 'object') {
    return false;
  }
  if (objA === objB) return true;
  return (
    JSON.stringify(objA, Object.keys(objA).sort()) ===
    JSON.stringify(objB, Object.keys(objB).sort())
  );
}

let weatherSubscription = null;
let temperatureUnitSubscription = null;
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

let prevPayload = {};

function processDataPacket(packet) {
  if (packet.instances && packet.instances.length > 0) {
    var payload = {};
    const properties = packet.instances[0].properties || {};
    payload.MAYBE_CURRENT_LOCATION = (
      ((properties.name || {}).shortText || {}).text || ''
    ).toUpperCase();
    payload.IS_DAY = calculateIsDay(properties.sunrise, properties.sunset);
    payload.WEATHER_CONDITION = mapWeatherCondition(properties.condition_code);
    payload.TEMPERATURE = deriveCelsiusTenths(properties.temperature);
    if (!areEqualObjects(payload, prevPayload)) {
      // Send revised packet to the watch face
      prevPayload = payload;
      if (payload.TEMPERATURE != WEATHER_TEMP_INVALID_CELSIUS_TENTHS) {
        // Temperature tenths are valid
        if (previousUnit == -1) {
          // Temperature Unit hasn't been sent yet; let's use the default Farhenheit
          payload.TEMP_UNIT = 0;
        }
      }
      requestQ.enqueue(() => {
        return new Promise((resolve) =>
          sendPayload({ payload, success: resolve, failure: resolve })
        );
      });
    }
  }
}

function subscribeToWeatherLocation() {
  if (!weatherSubscription && typeof Pebble.subscribeToSource === 'function') {
    weatherSubscription = Pebble.subscribeToSource({
      category: 'weather',
      item: 'location',
      properties: ['name', 'temperature', 'condition_code', 'sunrise', 'sunset'],
      limit: 1,
      onData: (packet) => processDataPacket(packet),
      onError: (err) => console.log('Pebble weather subscription failed: ' + err.code),
    });
  }
}

function subscribeToTemperatureUnit() {
  if (!temperatureUnitSubscription && typeof Pebble.subscribeToSource === 'function') {
    temperatureUnitSubscription = Pebble.subscribeToSource({
      category: 'preferences',
      item: 'units',
      properties: ['temperature'],
      onData: ({ instances = [] }) => {
        const temperature = ((instances[0] || {}).properties || {}).temperature;
        const unit = temperature && temperature.shortText && temperature.shortText.text;
        if ((unit !== '°F' && unit !== '°C') || unit === previousUnit) {
          return;
        }

        previousUnit = unit;
        const payload = { TEMP_UNIT: unit === '°F' ? 0 : 1 };
        requestQ.enqueue(() => {
          return new Promise((resolve) =>
            sendPayload({ payload, success: resolve, failure: resolve })
          );
        });
      },
      onError: (err) => console.log('Temperature preference subscription failed: ' + err.code),
    });
  }
}
