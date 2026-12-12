# JavaScript tests

These tests run the production PebbleKit JS (PKJS) entry point on your computer. They check what the companion subscribes to, what it sends to the watch, and how it handles delivery results. Install the development tools with `npm ci`. The checks run without a Pebble build, an emulator, or a network connection.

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
| [`index.test.js`](index.test.js) | Startup handshake, plugin or polling selection, settings events and outgoing settings, and queue behavior during retries. |
| [`weather_location.test.js`](weather_location.test.js) | Plugin subscriptions, weather and location payloads, temperature preferences, fallback, duplicate suppression, and retry behavior. |
| [`harness.js`](harness.js) | Loads the production entry point in a fresh JS context for each `createHarness()` call. Supplies simulated Pebble events, plugin subscriptions, AppMessage callbacks, time, and Clay. |

The tests drive the same event handlers and plugin callbacks the companion uses. Use `harness.messages` to check what was sent and in what order. It holds a snapshot of each send attempt.

With manual acknowledgments, `harness.pendingSends` holds each pending send's original payload and callbacks. Use those payloads to check that a retry reuses the same object and a new send gets its own.

The Clay stub lets tests check how PKJS handles configuration events and sends settings. The real Clay page and AppMessage delivery require an emulator or phone companion check.

## Add a case

Add a named `test()` to the file that owns the behavior. Create a fresh harness inside the case and drive it with a Pebble event or a plugin's `onData` callback. For a plugin case, `await harness.sync()` supplies the watch's reply so PKJS registers the subscriptions. Use `await settlePromises()` after input that queues work, then check the outgoing packets, including any send that should be suppressed.

The harness acknowledges sends by default. For an ordering or retry case, use `createHarness({ autoAcknowledge: false })`. For example, in the settings retry case, `await harness.settleMessage(false)` fails the first send. The test submits the second settings change and checks that it waits. `await harness.fireTimer(1000)` runs the first retry without waiting a real second. `await harness.settleMessage()` acknowledges the retry and lets the second send proceed.
