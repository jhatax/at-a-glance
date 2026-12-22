const assert = require('node:assert/strict');
const { test } = require('node:test');
const { createHarness, settlePromises } = require('./harness');

test('ready sends SYNC and waits for the watch reply before subscribing', async () => {
  const harness = createHarness();
  harness.emit('ready');
  await settlePromises();

  assert.deepEqual(harness.messages, [{ SYNC: 1 }]);
  assert.equal(harness.subscriptions.length, 0);

  await harness.sync();
  assert.deepEqual(
    harness.subscriptions.map(({ category, item }) => category + '/' + item),
    ['preferences/units', 'weather/location']
  );
});

test('unrelated or incomplete messages do not start subscriptions', async () => {
  const harness = createHarness();
  for (const event of [
    undefined,
    {},
    { payload: null },
    { payload: {} },
    { payload: { PING: 1 } },
    { payload: { SYNC: 0 } },
    { payload: { SYNC: 2 } },
    { payload: { SYNC: '1' } },
  ]) {
    harness.emit('appmessage', event);
  }

  assert.equal(harness.subscriptions.length, 0);
  assert.deepEqual(harness.messages, []);
});

test('repeated SYNC replies keep one subscription for each source', async () => {
  const harness = createHarness();
  await harness.sync();
  await harness.sync();

  assert.equal(harness.subscriptions.length, 2);
  assert.equal(harness.timers.size, 0);
});

test('a phone without the Plugins API polls after SYNC and again after 30 minutes', async () => {
  const requests = [];
  let geolocationOptions;
  let weather = { temperature_2m: 20.5, weather_code: 2, is_day: 1 };
  let lookupAvailable = true;
  let city = ' Portland ';
  let latitude = 45;
  const interval = 30 * 60 * 1000;
  const harness = createHarness({
    pluginsAvailable: false,
    navigator: {
      geolocation: {
        getCurrentPosition(success, _failure, options) {
          requests.push('geolocation');
          geolocationOptions = structuredClone(options);
          success({ coords: { latitude, longitude: -120 } });
        },
      },
    },
    XMLHttpRequest: class {
      open(method, url) {
        assert.equal(method, 'GET');
        this.host = new URL(url).hostname;
        requests.push(this.host);
      }
      setRequestHeader() {}
      send() {
        const isWeather = this.host === 'api.open-meteo.com';
        this.status = isWeather || lookupAvailable ? 200 : 503;
        this.responseText = JSON.stringify(
          isWeather ? { current: weather } : { address: { city } }
        );
        this.onload();
      }
    },
  });
  harness.emit('ready');
  await settlePromises();
  assert.deepEqual(requests, []);
  assert.deepEqual(harness.messages, [{ SYNC: 1 }]);

  harness.emit('appmessage', { payload: { SYNC: 1 } });
  await harness.sync();

  assert.deepEqual(geolocationOptions, {
    timeout: 15000,
    maximumAge: 600000,
    enableHighAccuracy: false,
  });
  assert.deepEqual(harness.messages, [
    { SYNC: 1 },
    { PING: 1 },
    { TEMPERATURE: 205, WEATHER_CONDITION: 2, IS_DAY: 1 },
    { MAYBE_CURRENT_LOCATION: 'PORTLAND' },
  ]);
  assert.deepEqual(requests, ['geolocation', 'api.open-meteo.com', 'nominatim.openstreetmap.org']);
  assert.equal(harness.subscriptions.length, 0);
  assert.deepEqual(
    [...harness.timers.values()].map(({ delay }) => delay),
    [interval]
  );

  weather = { temperature_2m: 17, weather_code: 3, is_day: 0 };
  latitude = 46;
  lookupAvailable = false;
  await harness.fireTimer(interval);

  assert.deepEqual(harness.messages.slice(4), [
    { PING: 1 },
    { TEMPERATURE: 170, WEATHER_CONDITION: 3, IS_DAY: 0 },
    { MAYBE_CURRENT_LOCATION: '' },
  ]);
  assert.deepEqual(
    [...harness.timers.values()].map(({ delay }) => delay),
    [interval]
  );

  weather = { temperature_2m: 18, is_day: 1 };
  lookupAvailable = true;
  city = ' Salem ';
  await harness.fireTimer(interval);

  assert.deepEqual(harness.messages.slice(7), [
    { PING: 1 },
    { TEMPERATURE: 0, WEATHER_CONDITION: -1, IS_DAY: 1 },
    { MAYBE_CURRENT_LOCATION: 'SALEM' },
  ]);

  weather = { temperature_2m: 18, weather_code: 3, is_day: 1 };
  latitude = 44;
  city = undefined;
  await harness.fireTimer(interval);

  assert.deepEqual(harness.messages.slice(10), [
    { PING: 1 },
    { TEMPERATURE: 180, WEATHER_CONDITION: 3, IS_DAY: 1 },
    { MAYBE_CURRENT_LOCATION: '' },
  ]);
});

test('polling keeps complete UTF-8 characters within the location byte budget', async () => {
  for (const [city, expected] of [
    [' San Juan Capistrano ', 'SAN JUAN CAPISTRANO'],
    ['a'.repeat(32) + 'éz', 'A'.repeat(32) + 'É'],
    ['a'.repeat(33) + 'éz', 'A'.repeat(33)],
    ['a'.repeat(33) + 'ß', 'A'.repeat(33) + 'S'],
    ['a'.repeat(30) + '😀z', 'A'.repeat(30) + '😀'],
    ['a'.repeat(31) + '😀z', 'A'.repeat(31)],
  ]) {
    const harness = createHarness({
      pluginsAvailable: false,
      navigator: {
        geolocation: {
          getCurrentPosition(success) {
            success({ coords: { latitude: 45, longitude: -120 } });
          },
        },
      },
      XMLHttpRequest: class {
        open(_method, url) {
          this.host = new URL(url).hostname;
        }
        setRequestHeader() {}
        send() {
          this.status = 200;
          this.responseText = JSON.stringify(
            this.host === 'api.open-meteo.com'
              ? { current: { temperature_2m: 20, weather_code: 0, is_day: 1 } }
              : { address: { city } }
          );
          this.onload();
        }
      },
    });
    await harness.sync();

    assert.deepEqual(harness.messages.at(-1), { MAYBE_CURRENT_LOCATION: expected }, city);
  }
});

test('plugin source errors leave both subscriptions active without starting polling', async () => {
  const harness = createHarness();
  await harness.sync();
  for (const code of ['PLUGIN_UNAVAILABLE', 'PERMISSION_DENIED', 'TIMEOUT']) {
    for (const subscription of harness.subscriptions) {
      subscription.onError({ code });
    }
  }
  await harness.sync();

  assert.equal(harness.subscriptions.length, 2);
  assert.deepEqual(harness.messages, []);
  assert.equal(harness.timers.size, 0);
});

test('opening configuration passes the Clay URL to Pebble', () => {
  const configurationUrl = 'https://example.test/clay?settings=watchface#configuration';
  const harness = createHarness({ configurationUrl });

  harness.emit('showConfiguration');

  assert.deepEqual(harness.openedUrls, [configurationUrl]);
});

function buildThemeControls(configuration, displayCapability) {
  const { config, customFn, meta } = configuration;
  const events = new Map();
  const controls = new Map();
  customFn.call({
    config,
    meta,
    EVENTS: { BEFORE_BUILD: 'beforeBuild', AFTER_BUILD: 'afterBuild' },
    on(event, handler) {
      events.set(event, handler);
    },
    getItemByMessageKey(key) {
      return controls.get(key);
    },
  });
  events.get('beforeBuild')?.();

  const themeItems = config
    .flatMap(({ items }) => items || [])
    .filter((item) => item.messageKey === 'THEME' || item.group === 'followPebble');
  for (const item of themeItems) {
    if (item.capabilities && !item.capabilities.includes(displayCapability)) continue;
    assert.equal(controls.has(item.messageKey), false, 'Duplicate Clay item ' + item.messageKey);
    controls.set(item.messageKey, {
      value: configuration.savedSettings[item.messageKey] ?? item.defaultValue,
      visible: true,
      get() {
        return this.value;
      },
      on(event, handler) {
        assert.equal(event, 'change');
        this.change = handler;
      },
      show() {
        this.visible = true;
      },
      hide() {
        this.visible = false;
      },
    });
  }
  events.get('afterBuild')?.();
  return controls;
}

for (const [label, messageKeyOverrides] of [
  ['missing theme keys', { THEME_MIXED: undefined, LIGHT_THEME: undefined, DARK_THEME: undefined }],
  ['an incomplete set of theme keys', { DARK_THEME: undefined }],
]) {
  test('Clay keeps the fixed-theme picker with ' + label, () => {
    const watchInfo = { platform: 'emery', firmware: { major: 4, minor: 45 } };
    const harness = createHarness({ watchInfo, messageKeyOverrides });
    harness.emit('showConfiguration');

    const [configuration] = harness.configurations;
    assert.equal(configuration.meta.userData.followPebbleAvailable, false);
    const controls = buildThemeControls(configuration, 'COLOR');
    assert.deepEqual([...controls.keys()], ['THEME']);
    assert.equal(controls.get('THEME').visible, true);
  });
}

for (const [platform, displayCapability, minor] of [
  ['aplite', 'BW', 4],
  ['basalt', 'COLOR', 4],
  ['chalk', 'COLOR', 4],
  ['diorite', 'BW', 4],
  ['emery', 'COLOR', 44],
  ['flint', 'BW', 45],
  ['gabbro', 'COLOR', 45],
]) {
  test('Clay switches theme controls on ' + platform, () => {
    const harness = createHarness({ watchInfo: { platform, firmware: { major: 4, minor } } });
    harness.emit('showConfiguration');

    const [configuration] = harness.configurations;
    assert.equal(configuration.meta.userData.followPebbleAvailable, true);
    const controls = buildThemeControls(configuration, displayCapability);
    const visible = () => [...controls].filter(([, item]) => item.visible).map(([key]) => key);
    const pickers = displayCapability === 'COLOR' ? ['LIGHT_THEME', 'DARK_THEME'] : [];
    const schedule = controls.get('THEME_MIXED');
    assert.deepEqual([...controls.keys()], ['THEME_MIXED', ...pickers, 'THEME']);
    assert.deepEqual(visible(), ['THEME_MIXED', 'THEME']);

    schedule.value = true;
    schedule.change();
    assert.deepEqual(visible(), ['THEME_MIXED', ...pickers]);

    schedule.value = false;
    schedule.change();
    assert.deepEqual(visible(), ['THEME_MIXED', 'THEME']);
  });
}

for (const platform of ['aplite', 'diorite', 'flint']) {
  test('Clay saves the theme schedule without light and dark pickers on ' + platform, async () => {
    const harness = createHarness({ watchInfo: { platform, firmware: { major: 4, minor: 4 } } });
    const { THEME, STEPS_GOAL } = harness.messageKeys;
    const healthSettings = platform === 'aplite' ? {} : { [STEPS_GOAL]: 10000 };

    for (const enabled of [true, false]) {
      harness.emit('webviewclosed', {
        response: JSON.stringify({ THEME_MIXED: enabled, THEME: 4 }),
      });
      await settlePromises();
    }

    assert.deepEqual(harness.messages, [
      { [THEME]: 5, ...healthSettings },
      { [THEME]: 4, ...healthSettings },
    ]);
  });
}

test('scheduled themes ignore numeric strings in either Clay picker', async () => {
  const harness = createHarness({ watchInfo: { platform: 'emery', firmware: { major: 4 } } });
  const { THEME, STEPS_GOAL } = harness.messageKeys;

  for (const [lightTheme, darkTheme] of [
    [2, 8],
    ['2', 8],
    [2, '8'],
  ]) {
    harness.emit('webviewclosed', {
      response: JSON.stringify({
        THEME_MIXED: 1,
        THEME: 4,
        LIGHT_THEME: lightTheme,
        DARK_THEME: darkTheme,
      }),
    });
    await settlePromises();
  }

  assert.deepEqual(harness.messages, [
    { [THEME]: 10, [STEPS_GOAL]: 10000 },
    { [THEME]: 4, [STEPS_GOAL]: 10000 },
    { [THEME]: 4, [STEPS_GOAL]: 10000 },
  ]);
});

for (const [label, platform, theme, orientation, expectedTheme, expectedOrientation] of [
  ['integer selections', undefined, 4, 1, 4, 1],
  ['numeric strings use the defaults', undefined, '4', '1', 1, 0],
  ['blank selections without watch info', undefined, '', '', 1, 0],
  ['non-numeric selections on Emery', 'emery', 'dark', 'vertical', 1, 0],
  ['non-numeric selections on Chalk', 'chalk', 'dark', 'vertical', 1, 1],
  ['non-numeric selections on Gabbro', 'gabbro', 'dark', 'vertical', 1, 1],
]) {
  test('saving ' + label + ' sends integer theme and battery orientation', async () => {
    const harness = createHarness({ watchInfo: platform ? { platform } : undefined });
    const { THEME, BATTERY_ORIENTATION } = harness.messageKeys;

    harness.emit('webviewclosed', {
      response: JSON.stringify({ THEME: theme, BATTERY_ORIENTATION: orientation }),
    });
    await settlePromises();

    assert.deepEqual(harness.messages, [
      { [THEME]: expectedTheme, [BATTERY_ORIENTATION]: expectedOrientation },
    ]);
  });
}

for (const [label, preset, custom, expected] of [
  ['preset when Clay serializes an empty custom goal as zero', 8000, 0, 8000],
  ['custom goal overrides the preset', 8000, 12000, 12000],
  ['custom goal below the former minimum', 8000, 3000, 3000],
  ['custom goal at the minimum', 8000, 1, 1],
  ['custom goal below the minimum', 8000, -1, 1],
  ['custom goal above the maximum', 8000, 40000, 32000],
  ['missing goal uses the default', undefined, undefined, 10000],
  ['string preset uses the default', '8000', 0, 10000],
  ['string custom goal uses the default', 8000, '12000', 10000],
]) {
  test('saving health settings sends one step goal for ' + label, async () => {
    const harness = createHarness({ watchInfo: { platform: 'emery', firmware: { major: 4 } } });
    const { THEME, STEPS_GOAL } = harness.messageKeys;

    harness.emit('webviewclosed', {
      response: JSON.stringify({
        THEME: 1,
        STEPS_GOAL_PRESET: preset,
        STEPS_GOAL_CUSTOM: custom,
      }),
    });
    await settlePromises();

    assert.deepEqual(harness.messages, [{ [THEME]: 1, [STEPS_GOAL]: expected }]);
  });
}

test('saving settings omits the step goal on a watch without Health', async () => {
  const harness = createHarness({ watchInfo: { platform: 'aplite', firmware: { major: 4 } } });
  const { THEME } = harness.messageKeys;

  harness.emit('webviewclosed', {
    response: JSON.stringify({
      THEME: 1,
      STEPS_GOAL_PRESET: 8000,
      STEPS_GOAL_CUSTOM: 12000,
    }),
  });
  await settlePromises();

  assert.deepEqual(harness.messages, [{ [THEME]: 1 }]);
});

function saveClayValues(harness, configuration, keys, selections = {}) {
  const items = configuration.config.flatMap(({ items }) => items || []);
  const response = Object.fromEntries(
    keys.map((key) => {
      const item = items.find(({ messageKey }) => messageKey === key);
      const value = selections[key] ?? configuration.savedSettings[key] ?? item.defaultValue;
      // Clay loads an absent value from the form default and serializes an empty integer as 0.
      const serialized =
        item.serializeValueAs === 'integer' ? Number.parseInt(value, 10) || 0 : value;
      return [key, serialized];
    })
  );
  harness.emit('webviewclosed', { response: JSON.stringify(response) });
}

test('fresh Clay saves the selected preset before the watch replies to SYNC', async () => {
  const harness = createHarness({ watchInfo: { platform: 'emery', firmware: { major: 4 } } });
  harness.emit('ready');
  await settlePromises();
  harness.emit('showConfiguration');

  saveClayValues(harness, harness.configurations[0], ['STEPS_GOAL_PRESET', 'STEPS_GOAL_CUSTOM'], {
    STEPS_GOAL_PRESET: 8000,
  });
  await settlePromises();

  assert.deepEqual(harness.messages, [{ SYNC: 1 }, { [harness.messageKeys.STEPS_GOAL]: 8000 }]);
});

for (const [label, initialClaySettings, goal] of [
  [
    'preset replaces a saved custom goal',
    { STEPS_GOAL_PRESET: '', STEPS_GOAL_CUSTOM: 12345 },
    8000,
  ],
  [
    'custom goal replaces a saved preset',
    { STEPS_GOAL_PRESET: 6000, STEPS_GOAL_CUSTOM: '' },
    12345,
  ],
]) {
  test('watch-to-Clay round trip: ' + label, async () => {
    const harness = createHarness({
      watchInfo: { platform: 'emery', firmware: { major: 4 } },
      initialClaySettings,
    });
    harness.emit('appmessage', { payload: { STEPS_GOAL: goal } });
    harness.emit('showConfiguration');

    saveClayValues(harness, harness.configurations[0], ['STEPS_GOAL_PRESET', 'STEPS_GOAL_CUSTOM']);
    await settlePromises();

    assert.deepEqual(harness.messages, [{ [harness.messageKeys.STEPS_GOAL]: goal }]);
  });
}

for (const [platform, displayCapability, scheduledTheme] of [
  ['emery', 'COLOR', { THEME_MIXED: true, LIGHT_THEME: 2, DARK_THEME: 8 }],
  ['flint', 'BW', { THEME_MIXED: true }],
]) {
  test('watch-to-Clay round trip restores a fixed theme on ' + platform, async () => {
    const harness = createHarness({
      watchInfo: { platform, firmware: { major: 4 } },
      initialClaySettings: { THEME: 1, ...scheduledTheme },
    });
    harness.emit('appmessage', { payload: { THEME: 4 } });
    harness.emit('showConfiguration');

    const [configuration] = harness.configurations;
    saveClayValues(harness, configuration, ['THEME', ...Object.keys(scheduledTheme)]);
    await settlePromises();

    const controls = buildThemeControls(configuration, displayCapability);
    assert.deepEqual(
      {
        scheduled: controls.get('THEME_MIXED').get(),
        fixedPickerVisible: controls.get('THEME').visible,
        themeSent: harness.messages[0][harness.messageKeys.THEME],
      },
      { scheduled: false, fixedPickerVisible: true, themeSent: 4 }
    );
  });
}

test('settings saves remain ordered while an earlier save retries', async () => {
  const harness = createHarness({ autoAcknowledge: false });
  await harness.sync();
  const displayModeKey = harness.messageKeys.THEME;

  harness.emit('webviewclosed', { response: JSON.stringify({ THEME: 1 }) });
  await settlePromises();
  const firstPayload = harness.pendingSends[0].payload;
  await harness.settleMessage(false);

  harness.emit('webviewclosed', { response: JSON.stringify({ THEME: 2 }) });
  await settlePromises();
  assert.deepEqual(harness.messages, [{ [displayModeKey]: 1 }]);
  assert.equal(harness.pendingSends.length, 0);

  await harness.fireTimer(1000);
  assert.deepEqual(harness.messages, [{ [displayModeKey]: 1 }, { [displayModeKey]: 1 }]);
  assert.strictEqual(harness.pendingSends[0].payload, firstPayload);
  await harness.settleMessage();
  assert.notStrictEqual(harness.pendingSends[0].payload, firstPayload);
  await harness.settleMessage();
  assert.deepEqual(harness.messages, [
    { [displayModeKey]: 1 },
    { [displayModeKey]: 1 },
    { [displayModeKey]: 2 },
  ]);
  assert.equal(harness.pendingSends.length, 0);
  assert.equal(harness.timers.size, 0);
  assert.equal(harness.subscriptions.length, 2);
});

test('exhausting the SYNC send retries lets the next queued message proceed', async () => {
  const harness = createHarness({ autoAcknowledge: false });
  const displayModeKey = harness.messageKeys.THEME;
  harness.emit('ready');
  harness.emit('webviewclosed', { response: JSON.stringify({ THEME: 1 }) });
  await settlePromises();
  const syncPayload = harness.pendingSends[0].payload;

  for (const delay of [1000, 2000, 3000]) {
    await harness.settleMessage(false);
    await harness.fireTimer(delay);
    assert.strictEqual(harness.pendingSends[0].payload, syncPayload);
  }
  await harness.settleMessage(false);

  assert.deepEqual(harness.messages, [
    { SYNC: 1 },
    { SYNC: 1 },
    { SYNC: 1 },
    { SYNC: 1 },
    { [displayModeKey]: 1 },
  ]);
  await harness.settleMessage();
  assert.equal(harness.timers.size, 0);

  harness.emit('ready');
  await settlePromises();
  assert.deepEqual(harness.messages.at(-1), { SYNC: 1 });
  assert.notStrictEqual(harness.pendingSends[0].payload, syncPayload);
  await harness.settleMessage();
});

test('closing configuration without saving sends no AppMessage', async () => {
  const harness = createHarness();
  await harness.sync();
  for (const event of [undefined, {}, { response: '' }]) {
    harness.emit('webviewclosed', event);
  }
  await settlePromises();

  assert.deepEqual(harness.messages, []);
  assert.equal(harness.subscriptions.length, 2);
});
