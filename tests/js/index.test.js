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
});

test('SYNC still works on a phone without the Plugins API', async () => {
  const harness = createHarness({ pluginsAvailable: false });
  harness.emit('ready');
  await settlePromises();
  await harness.sync();

  assert.deepEqual(harness.messages, [{ SYNC: 1 }]);
  assert.equal(harness.subscriptions.length, 0);
});

test('opening configuration passes the Clay URL to Pebble', () => {
  const configurationUrl = 'https://example.test/clay?settings=watchface#configuration';
  const harness = createHarness({ configurationUrl });

  harness.emit('showConfiguration');

  assert.deepEqual(harness.openedUrls, [configurationUrl]);
});

for (const [label, preset, custom, expected] of [
  ['preset', '8000', '', 8000],
  ['custom goal overrides the preset', '8000', '12000', 12000],
  ['custom goal below the former minimum', '8000', '3000', 3000],
  ['custom goal at the minimum', '8000', '1', 1],
  ['custom goal below the minimum', '8000', '0', 1],
  ['custom goal above the maximum', '8000', '40000', 32000],
  ['missing goal uses the default', '', '', 10000],
]) {
  test('saving health settings sends one step goal for ' + label, async () => {
    const harness = createHarness({ watchInfo: { platform: 'emery', firmware: { major: 4 } } });
    const { DISPLAY_MODE, STEPS_GOAL } = harness.messageKeys;

    harness.emit('webviewclosed', {
      response: JSON.stringify({
        DISPLAY_MODE: 1,
        STEPS_GOAL_PRESET: preset,
        STEPS_GOAL_CUSTOM: custom,
      }),
    });
    await settlePromises();

    assert.deepEqual(harness.messages, [{ [DISPLAY_MODE]: 1, [STEPS_GOAL]: expected }]);
  });
}

test('saving settings omits the step goal on a watch without Health', async () => {
  const harness = createHarness({ watchInfo: { platform: 'aplite', firmware: { major: 4 } } });
  const { DISPLAY_MODE } = harness.messageKeys;

  harness.emit('webviewclosed', {
    response: JSON.stringify({
      DISPLAY_MODE: 1,
      STEPS_GOAL_PRESET: '8000',
      STEPS_GOAL_CUSTOM: '12000',
    }),
  });
  await settlePromises();

  assert.deepEqual(harness.messages, [{ [DISPLAY_MODE]: 1 }]);
});

test('settings saves remain ordered while an earlier save retries', async () => {
  const harness = createHarness({ autoAcknowledge: false });
  await harness.sync();
  const displayModeKey = harness.messageKeys.DISPLAY_MODE;

  harness.emit('webviewclosed', { response: JSON.stringify({ DISPLAY_MODE: 1 }) });
  await settlePromises();
  const firstPayload = harness.pendingSends[0].payload;
  await harness.settleMessage(false);

  harness.emit('webviewclosed', { response: JSON.stringify({ DISPLAY_MODE: 2 }) });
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
  const displayModeKey = harness.messageKeys.DISPLAY_MODE;
  harness.emit('ready');
  harness.emit('webviewclosed', { response: JSON.stringify({ DISPLAY_MODE: 1 }) });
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
