const REQUEST_TIMEOUT = 15 * 1000;
const GEO_REQUEST_AGE = 10 * 60 * 1000;
const MAX_LOCATION_UTF8_BYTES = 34;
const WEATHER_UPDATE_INTERVAL_MS = 30 * 60 * 1000;

const location_request_options = {
  timeout: REQUEST_TIMEOUT,
  maximumAge: GEO_REQUEST_AGE,
  enableHighAccuracy: false,
};

function truncateLocationName(name) {
  let location = '';
  let bytes = 0;
  for (const character of name) {
    // Each percent escape represents one UTF-8 byte.
    const characterBytes = encodeURIComponent(character).replace(/%[0-9A-F]{2}/g, 'x').length;
    if (bytes + characterBytes > MAX_LOCATION_UTF8_BYTES) break;
    location += character;
    bytes += characterBytes;
  }
  return location;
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

function createRefreshController(requestQ, sendPayload) {
  var started = false;
  var lastKnownLocation = null;
  var lastKnownPin = null;
  var lastKnownClimate = null;

  if (!sendPayload || typeof sendPayload !== 'function') {
    throw new Error('Refresh controller requires weather and location sender to watchface');
  }

  function isSameLocation(coords) {
    // If the user hasn't moved more than 1km, treat it as the same
    const pos_tolerance = 0.02;

    if (lastKnownLocation) {
      var latDiff = Math.abs(lastKnownLocation.latitude - coords.latitude);
      var lonDiff = Math.abs(lastKnownLocation.longitude - coords.longitude);
    }

    return lastKnownLocation && latDiff < pos_tolerance && lonDiff < pos_tolerance;
  }

  function createXHRForPKJS(type, url, reject) {
    var xhr = new XMLHttpRequest();
    xhr.open('GET', url);
    xhr.setRequestHeader('User-Agent', 'PebbleWatchFace-AtAGlance');
    xhr.timeout = REQUEST_TIMEOUT;
    xhr.onerror = function () {
      reject(type + ' network request failed entirely.');
    };

    xhr.ontimeout = function () {
      reject(type + ' request timed out.');
    };

    xhr.onloadend = function () {
      if (xhr.status === 0) {
        reject(type + ' request ended without a response.');
      }
    };

    return xhr;
  }

  function reverseGPS(location) {
    return new Promise((resolve, reject) => {
      var url =
        'https://nominatim.openstreetmap.org/reverse?format=jsonv2&addressdetails=1&lat=' +
        location.latitude +
        '&lon=' +
        location.longitude;

      if (isSameLocation(location) && lastKnownPin) {
        resolve(lastKnownPin);
        return;
      }

      var xhr = createXHRForPKJS('Location', url, reject);
      xhr.onload = function () {
        if (xhr.status !== 200) {
          reject('HTTP request failed: status ' + xhr.status);
          return;
        }

        try {
          var address = JSON.parse(xhr.responseText).address;
          if (!address) {
            reject("Couldn't retrieve valid location during lookup");
            return;
          }
          if (!isSameLocation(location)) {
            // location has changed, need to reject this promise
            reject('Location changed during lookup');
            return;
          }
          const name =
            address.neighbourhood ||
            address.suburb ||
            address.village ||
            address.borough ||
            address.town ||
            address.city ||
            address.county ||
            address.state ||
            '';
          resolve(truncateLocationName(name.trim().toUpperCase()));
        } catch (e) {
          reject('Location fetch error: (' + e.code + '): ' + e.message);
        }
      };
      xhr.send();
    });
  }

  function fetchClimate(location) {
    return new Promise((resolve, reject) => {
      var url =
        'https://api.open-meteo.com/v1/forecast?latitude=' +
        location.latitude +
        '&longitude=' +
        location.longitude +
        '&current=temperature_2m,weather_code,is_day&temperature_unit=celsius';

      var xhr = createXHRForPKJS('Weather', url, reject);
      xhr.onload = function () {
        if (xhr.status !== 200) {
          reject('HTTP request failed: status ' + xhr.status);
          return;
        }

        try {
          let data = JSON.parse(xhr.responseText);
          let info = (data || {}).current;
          if (info) {
            let is_day = info.is_day;
            is_day = is_day === 0 || is_day === 1 ? is_day : useWallClockForIsDay();
            let temp = info.temperature_2m;
            let code = info.weather_code;
            if (
              Number.isFinite(temp) &&
              Number.isFinite(temp * 10) &&
              Number.isFinite(code) &&
              code >= 0
            ) {
              resolve({
                TEMPERATURE: Math.round(info.temperature_2m * 10),
                WEATHER_CONDITION: info.weather_code,
                IS_DAY: is_day,
              });
            } else {
              reject('Weather fetch retrieved invalid values');
              return;
            }
          } else {
            reject('Weather fetch retrieved invalid values');
            return;
          }
        } catch (e) {
          reject('Weather fetch error: (' + e.code + '): ' + e.message);
        }
      };
      xhr.send();
    });
  }

  // If this fails, other operations should complete
  function refreshClimate() {
    return fetchClimate(lastKnownLocation)
      .then((cli) => {
        var payload = {};
        if (cli && !areEqualObjects(cli, lastKnownClimate)) {
          Object.assign(payload, cli);
        }

        if (Object.keys(payload).length) {
          // Use promise adoption to chain this promise's execution to the request for
          // location, climate, and lookup. This ensures no out of order execution.
          return new Promise((resolve) =>
            sendPayload({
              payload: payload,
              success: () => {
                lastKnownClimate = Object.assign({}, cli);
                resolve();
              },
              failure: resolve,
            })
          );
        }
      })
      .catch(clearClimate);
  }

  // If this fails, other operations should complete
  function refreshLocationPin() {
    return reverseGPS(lastKnownLocation)
      .then((pin) => {
        var payload = {};
        if (pin !== null && lastKnownPin !== pin) {
          payload.MAYBE_CURRENT_LOCATION = pin;
        }

        if (Object.keys(payload).length) {
          return new Promise((resolve) =>
            sendPayload({
              payload: payload,
              success: () => {
                lastKnownPin = pin;
                resolve();
              },
              failure: resolve,
            })
          );
        }
      })
      .catch(clearLocation);
  }

  // If this fails, no other lookups should take place
  function requestLocation() {
    return new Promise((resolve, reject) => {
      if (typeof navigator === 'undefined' || !navigator.geolocation) {
        reject("Couldn't retrieve geolocation");
        return;
      }

      navigator.geolocation.getCurrentPosition(
        (pos) => {
          if (isSameLocation(pos.coords)) {
            resolve(lastKnownLocation);
            return;
          }

          // You are setting lastKnownLocation to a new value
          lastKnownLocation = {
            latitude: pos.coords.latitude,
            longitude: pos.coords.longitude,
          };
          // Therefore, set the lastKnownLookup to null so that it is retrieved
          lastKnownPin = null;
          resolve();
        },
        (e) => reject('Geolocation error: (' + e.code + '): ' + e.message),
        location_request_options
      );
    }).catch((err) =>
      clearClimate()
        .then(clearLocation)
        .then(() => Promise.reject(err))
    );
  }

  function clearClimate() {
    lastKnownClimate = null;
    return new Promise((resolve) =>
      sendPayload({
        payload: {
          TEMPERATURE: 0,
          WEATHER_CONDITION: -1,
          // Synchronize with product decision made in `watchface.c` to switch to the 'Light' theme
          // when climate cannot be received if the user has theme switching enabled. This serves as
          // a visual indicator that data could not be retrieved.
          IS_DAY: 1,
        },
        success: resolve,
        failure: resolve,
      })
    );
  }

  function clearLocation() {
    lastKnownLocation = null;
    lastKnownPin = null;
    return new Promise((resolve) =>
      sendPayload({
        payload: { MAYBE_CURRENT_LOCATION: '' },
        success: resolve,
        failure: resolve,
      })
    );
  }

  function fetchWaitRepeat() {
    // Decision: End the chain if `requestLocation` fails.
    // Rationale: Subsequent calls need an updated location.
    // Implication: When location cannot be determined, payloads that clear climate and
    // location on the watch face will be sent, a `rejected Promise` will end the chain, and
    // the system will wait for `WEATHER_UPDATE_INTERVAL_MS` to try again.
    // Decision: Accept the implication of sending climate and location as independent payloads.
    // Rationale: An operation's success or failure doesn't block other operations in the chain.
    // Implication: Potentially one extra message sent to the watch, which may impact battery life.
    requestQ.enqueue(() => {
      return new Promise((resolve, reject) => {
        sendPayload({
          payload: { PING: 1 },
          success: resolve,
          failure: reject,
          maxAttempts: 3,
        });
      })
        .then(requestLocation)
        .then(refreshClimate)
        .then(refreshLocationPin)
        .catch((_) => null)
        .finally(() => setTimeout(fetchWaitRepeat, WEATHER_UPDATE_INTERVAL_MS));
    });
  }

  return () => {
    if (started) return;
    started = true;
    fetchWaitRepeat();
  };
}

function useWallClockForIsDay() {
  const now_hrs = new Date(Date.now()).getHours();
  return now_hrs >= 7 && now_hrs < 19 ? 1 : 0;
}

module.exports = {
  createRefreshController: createRefreshController,
  areEqualObjects: areEqualObjects,
  useWallClockForIsDay: useWallClockForIsDay,
};
