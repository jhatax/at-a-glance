const assert = require('node:assert/strict');
const { readFileSync } = require('node:fs');
const { join } = require('node:path');
const { createContext, runInContext } = require('node:vm');

const filename = join(__dirname, '../../src/pkjs/index.js');
const source = readFileSync(filename, 'utf8');
const pollingFilename = join(__dirname, '../../src/pkjs/weather_location.js');
const pollingSource = readFileSync(pollingFilename, 'utf8');
const manifestMessageKeys = require('../../package.json').pebble.messageKeys;
const config = require('../../src/pkjs/config.json');

function settlePromises() {
  return new Promise(setImmediate);
}

function createHarness({
  autoAcknowledge = true,
  pluginsAvailable = true,
  now = 0,
  watchInfo,
  configurationUrl,
  initialClaySettings = {},
  messageKeyOverrides,
  navigator,
  XMLHttpRequest,
} = {}) {
  const listeners = new Map();
  const subscriptions = [];
  const messages = [];
  const openedUrls = [];
  const configurations = [];
  const pendingSends = [];
  const timers = new Map();
  const storage = new Map([['clay-settings', JSON.stringify(initialClaySettings)]]);
  let nextTimerId = 1;
  const messageKeys = { ...manifestMessageKeys, ...messageKeyOverrides };

  const Pebble = {
    addEventListener(name, handler) {
      assert.equal(listeners.has(name), false, 'Duplicate listener for ' + name);
      listeners.set(name, handler);
    },
    openURL(url) {
      openedUrls.push(url);
    },
    sendAppMessage(payload, success, failure) {
      messages.push({ ...payload });
      if (autoAcknowledge) {
        success();
      } else {
        pendingSends.push({ payload, success, failure });
      }
    },
  };

  if (watchInfo !== undefined) {
    Pebble.getActiveWatchInfo = () => watchInfo;
  }

  if (pluginsAvailable) {
    Pebble.subscribeToSource = (options) => {
      subscriptions.push(options);
      return { unsubscribe() {} };
    };
  }

  const context = createContext({
    Pebble,
    navigator,
    XMLHttpRequest,
    localStorage: {
      getItem: (key) => storage.get(key) ?? null,
      setItem: (key, value) => storage.set(key, String(value)),
    },
    Date: class extends Date {
      static now() {
        return now;
      }
    },
    console,
    require(name) {
      switch (name) {
        case '@rebble/clay':
          return class Clay {
            constructor(form, customFn) {
              this.config = form;
              this.customFn = customFn;
              this.meta = { userData: {} };
            }

            generateUrl() {
              configurations.push({
                config: structuredClone(this.config),
                customFn: this.customFn,
                meta: structuredClone(this.meta),
                savedSettings: JSON.parse(storage.get('clay-settings')),
              });
              return configurationUrl;
            }

            getSettings(response) {
              return Object.fromEntries(
                Object.entries(JSON.parse(response)).map(([key, value]) => [
                  messageKeys[key],
                  value,
                ])
              );
            }
          };
        case 'message_keys':
          return messageKeys;
        case './config.json':
          return config;
        case './clay-themes':
          return require('../../src/pkjs/clay-themes.js');
        case './weather_location': {
          const module = { exports: {} };
          runInContext('(function (module) {\n' + pollingSource + '\n})', context, {
            filename: pollingFilename,
          })(module);
          return module.exports;
        }
        default:
          assert.fail('Unexpected dependency: ' + name);
      }
    },
    setTimeout(callback, delay) {
      const id = nextTimerId++;
      timers.set(id, { callback, delay });
      return id;
    },
  });
  runInContext(source, context, { filename });

  function emit(name, event) {
    assert.ok(listeners.has(name), 'Missing listener for ' + name);
    listeners.get(name)(event);
  }

  async function sync() {
    emit('appmessage', { payload: { SYNC: 1 } });
    await settlePromises();
  }

  async function settleMessage(succeeded = true) {
    const send = pendingSends.shift();
    assert.ok(send, 'Expected a pending AppMessage');
    if (succeeded) {
      send.success();
    } else {
      send.failure({ code: 1, message: 'Simulated delivery failure' });
    }
    await settlePromises();
  }

  async function fireTimer(delay) {
    const entry = [...timers].find(([, timer]) => timer.delay === delay);
    assert.ok(entry, 'Expected a timer for ' + delay + ' ms');
    const [id, timer] = entry;
    timers.delete(id);
    timer.callback();
    await settlePromises();
  }

  return {
    emit,
    sync,
    messageKeys,
    subscriptions,
    messages,
    openedUrls,
    configurations,
    pendingSends,
    settleMessage,
    fireTimer,
    timers,
  };
}

module.exports = { createHarness, settlePromises };
