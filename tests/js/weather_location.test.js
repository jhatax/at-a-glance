const assert = require('node:assert/strict');
const { test } = require('node:test');
const { createHarness, settlePromises } = require('./harness');

const sunriseSeconds = Date.parse('2026-12-06T16:00:00Z') / 1000;
const sunsetSeconds = Date.parse('2026-12-07T01:00:00Z') / 1000;
const timestamp = (value) => ({ timestamp: { value } });
const sunrise = timestamp(sunriseSeconds);
const sunset = timestamp(sunsetSeconds);
const forecastStart = Date.parse('2026-12-06T08:00:00Z') / 1000;
const secondsPerDay = 86400;
const dailyTimestampSeries = (values) => ({
  series: { start: forecastStart, stepSec: secondsPerDay, timestamp: { values } },
});
const weatherProperties = {
  temperature: { numericValue: { value: 20, unit: '°C' } },
  condition_code: { longText: { text: 'sun' } },
  sunrise,
  sunset,
};

const conditionCodes = [
  ['sun', 0],
  ['partly_cloudy', 2],
  ['cloudy', 3],
  ['light_rain', 61],
  ['heavy_rain', 65],
  ['light_snow', 71],
  ['heavy_snow', 75],
  ['rain_and_snow', 66],
];

for (const [text, expected] of conditionCodes) {
  test(
    'sends Pebble condition ' + text + ' as ' + expected + ' from either text field',
    async () => {
      for (const field of ['longText', 'shortText']) {
        const harness = createHarness({ now: sunriseSeconds * 1000 });
        await harness.sync();
        const weather = harness.subscriptions.find(({ category }) => category === 'weather');

        weather.onData({
          instances: [
            { properties: { ...weatherProperties, condition_code: { [field]: { text } } } },
          ],
        });
        await settlePromises();

        assert.deepEqual(
          harness.messages,
          [
            {
              TEMPERATURE: 200,
              WEATHER_CONDITION: expected,
              IS_DAY: 1,
              MAYBE_CURRENT_LOCATION: '',
              TEMP_UNIT: 0,
            },
          ],
          field
        );
      }
    }
  );
}

test('weather sends the long-text condition when both shapes are present', async () => {
  const harness = createHarness({ now: sunriseSeconds * 1000 });
  await harness.sync();
  const weather = harness.subscriptions.find(({ category }) => category === 'weather');
  const condition_code = { longText: { text: 'partly_cloudy' }, shortText: { text: 'cloudy' } };

  weather.onData({ instances: [{ properties: { ...weatherProperties, condition_code } }] });
  await settlePromises();

  assert.deepEqual(harness.messages, [
    { TEMPERATURE: 200, WEATHER_CONDITION: 2, IS_DAY: 1, MAYBE_CURRENT_LOCATION: '', TEMP_UNIT: 0 },
  ]);
});

for (const [label, now, expected] of [
  ['just before sunrise', sunriseSeconds * 1000 - 1, 0],
  ['at sunrise', sunriseSeconds * 1000, 1],
  ['between sunrise and sunset across UTC midnight', Date.parse('2026-12-07T00:30:00Z'), 1],
  ['just before sunset', sunsetSeconds * 1000 - 1, 1],
  ['at sunset', sunsetSeconds * 1000, 0],
  ['after sunset', sunsetSeconds * 1000 + 1, 0],
]) {
  test('weather sends IS_DAY as ' + expected + ' ' + label, async () => {
    const harness = createHarness({ now });
    await harness.sync();
    const weather = harness.subscriptions.find(({ category }) => category === 'weather');

    weather.onData({ instances: [{ properties: weatherProperties }] });
    await settlePromises();

    assert.deepEqual(harness.messages, [
      {
        TEMPERATURE: 200,
        WEATHER_CONDITION: 0,
        IS_DAY: expected,
        MAYBE_CURRENT_LOCATION: '',
        TEMP_UNIT: 0,
      },
    ]);
  });
}

test('weather derives IS_DAY from daily sunrise and sunset series', async () => {
  const { temperature, condition_code } = weatherProperties;
  const properties = {
    temperature,
    condition_code,
    daily_sunrise: dailyTimestampSeries([sunriseSeconds, sunriseSeconds + secondsPerDay]),
    daily_sunset: dailyTimestampSeries([sunsetSeconds, sunsetSeconds + secondsPerDay]),
  };

  for (const [seconds, isDay] of [
    [sunriseSeconds, 1],
    [sunsetSeconds, 0],
  ]) {
    const harness = createHarness({ now: seconds * 1000 });
    await harness.sync();
    const weather = harness.subscriptions.find(({ category }) => category === 'weather');

    weather.onData({ instances: [{ properties }] });
    await settlePromises();

    assert.deepEqual(harness.messages, [
      {
        TEMPERATURE: 200,
        WEATHER_CONDITION: 0,
        IS_DAY: isDay,
        MAYBE_CURRENT_LOCATION: '',
        TEMP_UNIT: 0,
      },
    ]);
  }
});

const dailySunriseSeconds = sunriseSeconds + 3600;
const dailySunsetSeconds = sunsetSeconds + 3600;

for (const [description, scalars, expectedSunrise, expectedSunset] of [
  [
    'prefers scalar sunrise and sunset when both forms are present',
    { sunrise, sunset },
    sunriseSeconds,
    sunsetSeconds,
  ],
  ['uses scalar sunrise and daily sunset', { sunrise }, sunriseSeconds, dailySunsetSeconds],
  ['uses daily sunrise and scalar sunset', { sunset }, dailySunriseSeconds, sunsetSeconds],
  [
    'falls back to daily sunrise when the scalar timestamp has no value',
    { sunrise: { timestamp: {} }, sunset },
    dailySunriseSeconds,
    sunsetSeconds,
  ],
  [
    'falls back to daily sunset when the scalar timestamp is non-numeric',
    { sunrise, sunset: timestamp(String(sunsetSeconds)) },
    sunriseSeconds,
    dailySunsetSeconds,
  ],
]) {
  test('weather ' + description, async () => {
    const { temperature, condition_code } = weatherProperties;
    const properties = {
      temperature,
      condition_code,
      ...scalars,
      daily_sunrise: dailyTimestampSeries([dailySunriseSeconds]),
      daily_sunset: dailyTimestampSeries([dailySunsetSeconds]),
    };

    for (const [label, now, isDay] of [
      ['just before sunrise', expectedSunrise * 1000 - 1, 0],
      ['at sunrise', expectedSunrise * 1000, 1],
      ['just before sunset', expectedSunset * 1000 - 1, 1],
      ['at sunset', expectedSunset * 1000, 0],
    ]) {
      const harness = createHarness({ now });
      await harness.sync();
      const weather = harness.subscriptions.find(({ category }) => category === 'weather');

      weather.onData({ instances: [{ properties }] });
      await settlePromises();

      assert.deepEqual(
        harness.messages.map((message) => message.IS_DAY),
        [isDay],
        label
      );
    }
  });
}

test('weather subscribes to the first location without a property filter', async () => {
  const harness = createHarness();
  await harness.sync();
  const weather = harness.subscriptions.find(({ category }) => category === 'weather');

  assert.equal(weather.item, 'location');
  assert.equal(weather.limit, 1);
  assert.equal(weather.plugin, undefined);
  assert.equal(Object.hasOwn(weather, 'properties'), false);
});

test('weather uses only the first location when a packet has multiple instances', async () => {
  const harness = createHarness({ now: sunriseSeconds * 1000 });
  await harness.sync();
  const weather = harness.subscriptions.find(({ category }) => category === 'weather');

  weather.onData({
    instances: [
      { properties: { ...weatherProperties, name: { shortText: { text: 'Palo Alto' } } } },
      {
        properties: {
          ...weatherProperties,
          name: { shortText: { text: 'London' } },
          temperature: { numericValue: { value: 12, unit: '°C' } },
          condition_code: { longText: { text: 'light_rain' } },
        },
      },
    ],
  });
  await settlePromises();

  assert.deepEqual(harness.messages, [
    {
      TEMPERATURE: 200,
      WEATHER_CONDITION: 0,
      IS_DAY: 1,
      MAYBE_CURRENT_LOCATION: 'PALO ALTO',
      TEMP_UNIT: 0,
    },
  ]);
});

// These cases check AppMessage precision. Whole-degree rounding applies to the display.
for (const [value, unit, expected] of [
  [67, '°F', 194],
  [32, '°F', 0],
  [14, '°F', -100],
  [-40, '°F', -400],
  [0, '°F', -178],
  [0, '°C', 0],
  [20, '°C', 200],
  [2.55, '°C', 26],
  [-2.55, '°C', -26],
  [-160, '°C', -1600],
  [160, '°C', 1600],
]) {
  test('sends ' + value + unit + ' as ' + expected + ' Celsius tenths', async () => {
    const harness = createHarness({ now: sunriseSeconds * 1000 });
    await harness.sync();
    const weather = harness.subscriptions.find(({ category }) => category === 'weather');

    weather.onData({
      instances: [
        { properties: { ...weatherProperties, temperature: { numericValue: { value, unit } } } },
      ],
    });
    await settlePromises();

    assert.deepEqual(harness.messages, [
      {
        TEMPERATURE: expected,
        WEATHER_CONDITION: 0,
        IS_DAY: 1,
        MAYBE_CURRENT_LOCATION: '',
        TEMP_UNIT: 0,
      },
    ]);
  });
}

test('out-of-range weather sends only location and the startup temperature unit', async () => {
  const harness = createHarness({ now: sunriseSeconds * 1000 });
  await harness.sync();
  const weather = harness.subscriptions.find(({ category }) => category === 'weather');
  const properties = {
    name: { shortText: { text: 'Oakland' } },
    temperature: { numericValue: { value: 161, unit: '°C' } },
    condition_code: { longText: { text: 'sun' } },
    sunrise,
    sunset,
  };

  weather.onData({ instances: [{ properties }] });
  await settlePromises();

  assert.deepEqual(harness.messages, [{ MAYBE_CURRENT_LOCATION: 'OAKLAND', TEMP_UNIT: 0 }]);
});

test('missing weather temperature sends only location when the unit is known', async () => {
  const harness = createHarness();
  await harness.sync();
  const weather = harness.subscriptions.find(({ category }) => category === 'weather');
  const preference = harness.subscriptions.find(({ category }) => category === 'preferences');
  preference.onData({
    instances: [{ properties: { temperature: { shortText: { text: '°C' } } } }],
  });
  await settlePromises();

  weather.onData({
    instances: [{ properties: { name: { shortText: { text: 'Oakland' } } } }],
  });
  await settlePromises();

  assert.deepEqual(harness.messages, [{ TEMP_UNIT: 1 }, { MAYBE_CURRENT_LOCATION: 'OAKLAND' }]);
});

for (const [label, invalidProperties] of [
  ['missing temperature', { temperature: undefined }],
  ['unsupported temperature unit', { temperature: { numericValue: { value: 20, unit: 'K' } } }],
  ['missing sunrise', { sunrise: undefined }],
  ['missing sunset timestamp', { sunset: {} }],
  ['non-numeric sunrise', { sunrise: timestamp(String(sunriseSeconds)) }],
  ['non-finite sunset', { sunset: timestamp(Infinity) }],
  [
    'a missing first-day sunrise in the daily series',
    {
      sunrise: undefined,
      daily_sunrise: dailyTimestampSeries([null, sunriseSeconds + secondsPerDay]),
    },
  ],
  [
    'a missing first-day sunset in the daily series',
    {
      sunset: undefined,
      daily_sunset: dailyTimestampSeries([null, sunsetSeconds + secondsPerDay]),
    },
  ],
  [
    'daily sun times available only for the next day',
    {
      sunrise: undefined,
      sunset: undefined,
      daily_sunrise: dailyTimestampSeries([null, sunriseSeconds + secondsPerDay]),
      daily_sunset: dailyTimestampSeries([null, sunsetSeconds + secondsPerDay]),
    },
  ],
  ['equal sunrise and sunset', { sunset: sunrise }],
  ['sunset before sunrise', { sunrise: sunset, sunset: sunrise }],
  ['missing condition', { condition_code: undefined }],
  ['empty condition', { condition_code: {} }],
  ['missing condition text', { condition_code: { longText: {} } }],
  ['unrecognized condition', { condition_code: { longText: { text: 'unsupported' } } }],
]) {
  test('weather with ' + label + ' sends only changed location data', async () => {
    const harness = createHarness({ now: sunriseSeconds * 1000 });
    await harness.sync();
    const weather = harness.subscriptions.find(({ category }) => category === 'weather');
    const properties = {
      ...weatherProperties,
      ...invalidProperties,
      name: { shortText: { text: 'Oakland' } },
    };
    const packet = { instances: [{ properties }] };

    weather.onData(packet);
    await settlePromises();
    weather.onData(packet);
    await settlePromises();

    assert.deepEqual(harness.messages, [{ MAYBE_CURRENT_LOCATION: 'OAKLAND', TEMP_UNIT: 0 }]);
  });
}

test('weather trims location text and clears the label when the name is missing or blank', async () => {
  const harness = createHarness({ now: sunriseSeconds * 1000 });
  await harness.sync();
  const weather = harness.subscriptions.find(({ category }) => category === 'weather');
  const preference = harness.subscriptions.find(({ category }) => category === 'preferences');
  preference.onData({
    instances: [{ properties: { temperature: { shortText: { text: '°C' } } } }],
  });

  const changedWeather = {
    ...weatherProperties,
    temperature: { numericValue: { value: 21, unit: '°C' } },
  };
  for (const properties of [
    { ...weatherProperties, name: { shortText: { text: ' \tOakland\t ' } } },
    { ...weatherProperties, name: { shortText: { text: 'Oakland' } } },
    changedWeather,
    { ...changedWeather, name: { shortText: { text: undefined } } },
    { ...changedWeather, name: { shortText: { text: 'Oakland' } } },
    { ...changedWeather, name: { shortText: { text: ' \t ' } } },
    { ...changedWeather, name: { shortText: { text: '' } } },
  ]) {
    weather.onData({ instances: [{ properties }] });
  }
  await settlePromises();

  assert.deepEqual(harness.messages, [
    { TEMP_UNIT: 1 },
    {
      MAYBE_CURRENT_LOCATION: 'OAKLAND',
      TEMPERATURE: 200,
      WEATHER_CONDITION: 0,
      IS_DAY: 1,
    },
    { TEMPERATURE: 210, WEATHER_CONDITION: 0, IS_DAY: 1, MAYBE_CURRENT_LOCATION: '' },
    { MAYBE_CURRENT_LOCATION: 'OAKLAND' },
    { MAYBE_CURRENT_LOCATION: '' },
  ]);
});

test('the first weather send includes the Fahrenheit fallback and an identical update sends nothing', async () => {
  const harness = createHarness({ now: sunriseSeconds * 1000 });
  await harness.sync();
  const weather = harness.subscriptions.find(({ category }) => category === 'weather');

  const packet = { instances: [{ properties: weatherProperties }] };
  weather.onData(packet);
  await settlePromises();
  weather.onData(packet);
  await settlePromises();

  assert.deepEqual(harness.messages, [
    { TEMPERATURE: 200, WEATHER_CONDITION: 0, IS_DAY: 1, MAYBE_CURRENT_LOCATION: '', TEMP_UNIT: 0 },
  ]);
});

test('weather retries reuse their payload and new plugin updates get fresh objects', async () => {
  const harness = createHarness({ autoAcknowledge: false });
  await harness.sync();
  const weather = harness.subscriptions.find(({ category }) => category === 'weather');
  const preference = harness.subscriptions.find(({ category }) => category === 'preferences');
  const temperature = { numericValue: { value: 20, unit: '°C' } };
  const packet = { instances: [{ properties: { ...weatherProperties, temperature } }] };

  weather.onData(packet);
  await settlePromises();
  const firstWeatherPayload = harness.pendingSends[0].payload;
  temperature.numericValue.value = 21;
  weather.onData(packet);
  for (const text of ['°C', '°F']) {
    preference.onData({ instances: [{ properties: { temperature: { shortText: { text } } } }] });
  }

  await harness.settleMessage(false);
  await harness.fireTimer(1000);
  assert.strictEqual(harness.pendingSends[0].payload, firstWeatherPayload);
  await harness.settleMessage();
  const secondWeatherPayload = harness.pendingSends[0].payload;
  await harness.settleMessage();
  const celsiusPayload = harness.pendingSends[0].payload;
  await harness.settleMessage();
  const fahrenheitPayload = harness.pendingSends[0].payload;
  await harness.settleMessage();

  assert.equal(
    new Set([firstWeatherPayload, secondWeatherPayload, celsiusPayload, fahrenheitPayload]).size,
    4
  );
  assert.deepEqual(
    harness.messages.map(({ TEMPERATURE, TEMP_UNIT }) => [TEMPERATURE, TEMP_UNIT]),
    [
      [200, 0],
      [200, 0],
      [210, undefined],
      [undefined, 1],
      [undefined, 0],
    ]
  );
});

test('temperature preference sends the first valid unit and each change in order', async () => {
  const harness = createHarness();
  await harness.sync();
  const preference = harness.subscriptions.find(({ category }) => category === 'preferences');

  assert.equal(preference.item, 'units');
  preference.onData({ instances: [] });
  for (const text of ['°F', '°F', 'unexpected', '°C', '°F']) {
    preference.onData({ instances: [{ properties: { temperature: { shortText: { text } } } }] });
  }
  await settlePromises();

  assert.deepEqual(harness.messages, [{ TEMP_UNIT: 0 }, { TEMP_UNIT: 1 }, { TEMP_UNIT: 0 }]);
});

for (const { label, category, properties, expected } of [
  {
    label: 'weather reading',
    category: 'weather',
    properties: weatherProperties,
    expected: {
      IS_DAY: 1,
      WEATHER_CONDITION: 0,
      TEMPERATURE: 200,
      MAYBE_CURRENT_LOCATION: '',
      TEMP_UNIT: 0,
    },
  },
  {
    label: 'temperature preference',
    category: 'preferences',
    properties: { temperature: { shortText: { text: '°C' } } },
    expected: { TEMP_UNIT: 1 },
  },
]) {
  test('a repeated ' + label + ' gets a fresh send after all four attempts fail', async () => {
    const harness = createHarness({ autoAcknowledge: false, now: sunriseSeconds * 1000 });
    await harness.sync();
    const subscription = harness.subscriptions.find((source) => source.category === category);

    subscription.onData({ instances: [{ properties }] });
    await settlePromises();
    for (const delay of [1000, 2000, 3000]) {
      await harness.settleMessage(false);
      await harness.fireTimer(delay);
    }
    await harness.settleMessage(false);
    assert.deepEqual(harness.messages, [expected, expected, expected, expected]);
    assert.equal(harness.timers.size, 0);

    subscription.onData({ instances: [{ properties }] });
    await settlePromises();
    assert.equal(harness.messages.length, 5, 'The repeated update should get a fresh send');
    assert.deepEqual(harness.messages[4], expected);
    await harness.settleMessage();

    subscription.onData({ instances: [{ properties }] });
    await settlePromises();
    assert.equal(harness.messages.length, 5, 'An acknowledged update should be suppressed');
  });
}
