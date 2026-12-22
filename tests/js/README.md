# JavaScript tests

These tests run the production PebbleKit JS (PKJS) entry point on your computer. They check what the companion subscribes to, what it sends to the watch, and how it handles delivery results. Install development tools with `npm ci`. These checks run without a Pebble build, an emulator, or a network connection.

## Adjacent

- [Validation](../../docs/Validation.md) explains when to use local tests, the emulator, or the phone companion.

## Run tests

Run the PKJS type check and the full JS suite from the repository root. `npm test` and both Git hooks also run them.

```sh
npm run test:js
```

Run `npm run typecheck:pkjs` for just the TypeScript check. It checks `src/pkjs` in place and emits no files. Keep PKJS source in JavaScript.

Run one file or use part of a case name to replay a failure:

```sh
node --test tests/js/weather_location.test.js
node --test --test-name-pattern='weather retries reuse their payload' tests/js/weather_location.test.js
```

## Execution and ownership

| File | Responsibility |
| --- | --- |
| [`index.test.js`](index.test.js) | Startup handshake, plugin or polling selection, settings events, watch-to-Clay settings round trips, polling place-name limits, and queue behavior during retries. |
| [`weather_location.test.js`](weather_location.test.js) | Plugin subscriptions, weather and location payloads, temperature preferences, fallback, duplicate suppression, and retry behavior. |
| [`harness.js`](harness.js) | Loads the production entry point in a fresh JS context for each `createHarness()` call. Supplies simulated Pebble events, plugin subscriptions, AppMessage callbacks, time, and Clay. |

Tests drive event handlers and plugin callbacks used by the companion. Use `harness.messages` to check what was sent and in what order. It holds a snapshot of each send attempt.

With manual acknowledgments, `harness.pendingSends` holds each pending send's original payload and callbacks. Use those payloads to check that a retry reuses the same object and a new send gets its own.

The Clay stub lets tests check how PKJS handles configuration events and sends settings. The real Clay page and AppMessage delivery require an emulator or phone companion check.

## Add a case

1. Add a named `test()` to the file that covers the behavior.
2. Call `createHarness()` inside the test. If you’re testing a plugin, call `await harness.sync()` so PKJS gets the watch’s reply and subscribes.
3. Send the Pebble event or call the plugin’s `onData` callback. If the input queues work, call `await settlePromises()`.
4. Check `harness.messages` for what was sent and in what order. If you expect a send to be skipped, check that it’s missing.

### Test a retry or send order

The harness acknowledges sends by default. To control when a send succeeds or fails, follow the [settings retry case](index.test.js#L504).

1. Create the harness with `createHarness({ autoAcknowledge: false })` and call `await harness.sync()`.
2. Submit the first settings change and call `await settlePromises()`. Fail the pending send with `await harness.settleMessage(false)`.
3. Submit the second change, call `await settlePromises()`, and check that it hasn’t been sent.
4. Call `await harness.fireTimer(1000)` to run the first retry. Check that it sends the first change again.
5. Call `await harness.settleMessage()` to acknowledge the retry. Check that the second change now sends, then acknowledge it too.
