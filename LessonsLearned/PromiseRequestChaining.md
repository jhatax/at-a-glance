# Promise request chaining

When I come back to a Promise chain, I start with one question. What has to finish before the next operation can begin? In the watch face's old weather poller, a refresh was finished when its AppMessage was acknowledged or the last retry failed. Starting the next operation any earlier could bring an old reading back onto the watch.

## Three Promise details I keep coming back to

**A handler's return value is what the next link waits for.** With `tail.then(() => send())`, the next link waits for the Promise from `send()`. With `tail.then(() => { send(); })`, the handler returns `undefined` and the chain can move on while the send is pending. Returning normally is exactly what I want when there is nothing to send.

**The function passed to `new Promise()` runs immediately.** JavaScript gives it `resolve` and `reject` and ignores its return value. Use those callbacks to tell the Promise when an older callback API finishes. If I write `new Promise(() => send())`, returning the inner Promise leaves the outer one pending. Use `.then()` to order work that already returns a Promise.

**Queue the function that will do the work.** In `tail.then(() => replay(cache))`, the cache is read when that handler runs. Reading it before adding the handler can capture an old value. Remember what each handler receives. `.then()` gets the previous result, and `.catch()` gets the rejection reason.

## Lessons from the watchface

1. **Carry the fresh refresh through delivery.** The original fresh path did this correctly. It returned a Promise that waited for the AppMessage acknowledgment or final failure. Acknowledgment updated the cache before releasing the next operation.
2. **Queue the replay before reading the cache.** The original replay read the old cache while a newer message awaited acknowledgment. The former delivery queue sent messages in submission order, so the old replay followed the fresh update. The reproduced sequence was 20°C → 21°C → 22°C → 21°C. Another 22°C reading was then suppressed because the phone already held 22°C in its cache. Passing the replay function to the request chain deferred the cache read until its turn and changed the sequence to 20°C → 21°C → 22°C → 22°C.
3. **Give the queue method and its stored Promise distinct names.** The first revision assigned a Promise to `this.chain` and also declared `chain()`. The instance property hid the method, so the call threw. The revised queue used `enqueue()` for the method and `Q` for the Promise.
4. **Return a Promise from the handler that should wait for it.** A `.then()` or `.catch()` handler can return a Promise and the next link waits for it. A `new Promise(executor)` executor runs immediately and JavaScript discards its return value. The nested replay wrapper resolved its inner Promise and left its outer Promise pending. One Promise tied to both delivery callbacks fixed it.
5. **Resolve when delivery reaches a final outcome.** Calling `resolve()` immediately after `updateClimateLocation()` released the request chain as soon as the send entered the delivery queue. Passing callbacks that resolve after acknowledgment or final failure moved completion to the right point.
6. **Check and read the cache when the replay starts.** An earlier queued refresh can clear a cache that was populated when replay was requested. Check availability inside the queued function. If the cache is empty, return normally so the next request can start. If a Promise was already created, resolve it without sending.
7. **Let clear own and return its Promise.** Clear and replay both used the same delivery callbacks. The intermediate `clearClimateAndLocation(resolve)` signature conflicted with `.catch(clearClimateAndLocation)`, which passed the rejection reason as the argument. The final helper created its own Promise. The rejection handler returned it directly, and the missing-data branch used `return clearClimateAndLocation()`. That kept both branches in the queue until delivery finished.

## Walk through the old polling flow

Before the December 7, 2026 move to Pebble plugins, the phone requested GPS coordinates, fetched weather and a location name, and remembered the last acknowledged data. A settings event could ask for a replay of that data. A failed refresh could clear it. All three paths used the same request queue and waited for delivery to finish.

```mermaid
sequenceDiagram
    participant Q as Request chain
    participant N as GPS and HTTP
    participant C as Phone cache
    participant D as Retry sender
    participant W as Watch

    Note over Q,W: Example order is fresh refresh, cached replay, then failed refresh
    Q->>N: Get coordinates, then weather and location name in parallel
    N-->>Q: Return both results
    Q->>C: Compare with the cache
    alt Data changed
        Q->>D: Send fresh fields and wait
        D->>W: Attempt delivery with bounded retries
        alt Acknowledged
            D-->>Q: Success callback
            Q->>C: Record acknowledged data
        else Attempts exhausted
            D-->>Q: Final failure callback
        end
    else Data unchanged
        Note over Q: Complete without sending
    end

    Q->>C: Replay reads the cache when its turn starts
    alt Cache contains a complete pair
        Q->>D: Send cached pair and wait
        D->>W: Attempt delivery with bounded retries
        D-->>Q: Acknowledgment or final failure
    else Cache is empty
        Note over Q: Complete without sending
    end

    Q->>N: Start the next acquisition
    N-->>Q: Failure or missing data
    Q->>C: Clear coordinates, climate, and lookup
    Q->>D: Send unavailable payload and wait
    D->>W: Attempt delivery with bounded retries
    D-->>Q: Acknowledgment or final failure
    Note over Q: The next queued operation can start
```

Startup sync and configuration used to call `kickoffUpdates()`. A changed interval or missing timer queued a connectivity probe, acquisition, delivery, and scheduling the next check. A failed probe skipped acquisition and scheduled the next check. With an unchanged interval and a timer already set, kickoff queued a replay. That replay read the cache when its turn came and finished without sending if a preceding refresh had cleared it.

Inside a refresh, `Promise.all()` joined a weather request and a place-name lookup. If one request failed, the combined Promise rejected while the other request could still finish. The ordered refresh owned every cache write, so a late network callback could finish without restoring data the refresh had already cleared.

## Run the polling example

This example sends a complete temperature and location snapshot. Its fake sender lets me choose when to acknowledge a packet or fail it after the last retry. Follow the case that queues a refresh, a replay, and one more refresh. The first send stays pending until I acknowledge it. The replay then sends the newly acknowledged reading. The final refresh sees that same reading and has nothing to send.

The queue gives the caller the original operation's Promise so the caller can see an unexpected rejection. It also keeps a tail with its own rejection handler so a failure leaves the next operation free to start.

```javascript
const assert = require('node:assert/strict');

function createRequestQueue() {
  let tail = Promise.resolve();

  return function enqueue(run) {
    const operation = tail.then(() => run());
    tail = operation.catch(() => {});
    return operation;
  };
}

function createWeatherOperations(acquireSnapshot, send) {
  const enqueue = createRequestQueue();
  let cached = null;

  function deliver(payload) {
    return new Promise((resolve) => {
      send(
        payload,
        () => resolve(true),
        () => resolve(false)
      );
    });
  }

  function clear() {
    cached = null;
    return deliver({ temperature: null, location: '' });
  }

  return {
    refresh() {
      return enqueue(async () => {
        let next;
        try {
          next = await acquireSnapshot();
        } catch {
          return clear();
        }
        if (!next) {
          return clear();
        }
        if (
          cached &&
          cached.temperature === next.temperature &&
          cached.location === next.location
        ) {
          return;
        }
        if (await deliver(next)) {
          cached = next;
        }
      });
    },
    replay() {
      return enqueue(() => {
        if (cached) {
          return deliver(cached);
        }
      });
    },
  };
}

async function verify() {
  const pending = [];
  const readings = [21, 22, 22, 23, new Error('GPS unavailable'), null, 24];
  const weather = createWeatherOperations(
    () => {
      const reading = readings.shift();
      if (reading instanceof Error) {
        return Promise.reject(reading);
      }
      return reading === null ? null : { temperature: reading, location: 'Oakland' };
    },
    (payload, acknowledge, fail) => pending.push({ payload, acknowledge, fail })
  );

  async function nextSend(temperature) {
    await new Promise(setImmediate);
    assert.equal(pending.length, 1);
    const send = pending.shift();
    assert.equal(send.payload.temperature, temperature);
    return send;
  }

  await weather.replay();
  assert.equal(pending.length, 0);

  const first = weather.refresh();
  (await nextSend(21)).acknowledge();
  await first;

  const fresh = weather.refresh();
  const replay = weather.replay();
  const unchanged = weather.refresh();
  (await nextSend(22)).acknowledge();
  const pendingReplay = await nextSend(22);
  assert.equal(readings[0], 22);
  pendingReplay.acknowledge();
  await Promise.all([fresh, replay, unchanged]);
  assert.equal(pending.length, 0);

  const failedSend = weather.refresh();
  const afterFailure = weather.replay();
  (await nextSend(23)).fail();
  (await nextSend(22)).fail();
  await Promise.all([failedSend, afterFailure]);

  const failedAcquisition = weather.refresh();
  const missingSnapshot = weather.refresh();
  const emptyReplay = weather.replay();
  const recovered = weather.refresh();
  const failedClear = await nextSend(null);
  assert.equal(readings.length, 2);
  failedClear.fail();
  const nextClear = await nextSend(null);
  assert.equal(nextClear.payload.location, '');
  assert.equal(readings.length, 1);
  nextClear.acknowledge();
  (await nextSend(24)).acknowledge();
  await Promise.all([failedAcquisition, missingSnapshot, emptyReplay, recovered]);
  assert.equal(pending.length, 0);

  const enqueue = createRequestQueue();
  const rejected = enqueue(() => {
    throw new Error('operation failed');
  });
  const following = enqueue(() => 42);
  await assert.rejects(rejected, /operation failed/);
  assert.equal(await following, 42);
}

const deadline = setTimeout(() => {
  throw new Error('Request chaining did not complete.');
}, 2000);

verify()
  .then(() => console.log('Request chaining checks passed.'))
  .catch((error) => {
    console.error(error);
    process.exitCode = 1;
  })
  .finally(() => clearTimeout(deadline));
```

Run the JavaScript block from the repository root. To see the old replay bug, move the cache read outside the queued function in `replay()` and use that saved value inside the handler. The test should fail when the replay tries to send the old reading.

````sh
awk '/^```javascript$/ { code = 1; next } /^```$/ && code { exit } code' LessonsLearned/PromiseRequestChaining.md | node --unhandled-rejections=strict
````

## Where the same idea shows up now

The watch sends its settings over AppMessage in the startup `SYNC` reply and after a successful settings save. Startup replies and later settings updates each have their own retry timer. PKJS stores the received settings in Clay's local storage so the next settings form opens with the watch's values. [From the watch back to Clay](../docs/SettingsandConfiguration.md#from-the-watch-back-to-clay)

The watch face uses Pebble plugins for weather and temperature units when the phone app provides the Plugins API. Other phone apps use the polling fallback. The watch face's companion code still builds updates when their turn starts, retries the same payload, and records what was sent on acknowledgment. Settings saves share the queue. Those completion and ordering rules also made the poller work.

- [Weather and location controller before plugins](https://github.com/jhatax/at-a-glance/blob/c6819c518c7bbaacb0854202b7ddfc96eba3b208/src/pkjs/weather_location.js) shows original refresh, replay, and clear paths.
- [Current PKJS entry point](../src/pkjs/index.js) shows the queue, plugin callbacks, and retry sender.
- [Settings and Configuration](../docs/SettingsandConfiguration.md#pkjs-message-delivery) describes the current delivery contract.
