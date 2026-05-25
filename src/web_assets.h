#pragma once

#include <pgmspace.h>

const char INDEX_HTML_TEMPLATE[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang='en'>
<head>
  <meta charset='UTF-8'>
  <meta name='viewport' content='width=device-width, initial-scale=1'>
  <title>ESP-01 Web</title>
  <style>
    body { font-family: sans-serif; max-width: 720px; margin: 2rem auto; padding: 0 1rem; }
    .card { border: 1px solid #ddd; border-radius: 12px; padding: 1rem; }
    .tabs { display: flex; gap: 0.5rem; margin-top: 0.75rem; }
    .tab-btn {
      border: 1px solid #ccc;
      background: #f9f9f9;
      border-radius: 8px;
      padding: 0.45rem 0.7rem;
      cursor: pointer;
    }
    .tab-btn.active {
      border-color: #2f6fdd;
      background: #eaf1ff;
      color: #1f4ea3;
      font-weight: 700;
    }
    .tab-panel { display: none; }
    .tab-panel.active { display: block; }
    code { background: #f3f3f3; padding: 0.15rem 0.35rem; border-radius: 6px; }
    #wifiSaveStatus { margin-top: 0.6rem; min-height: 1.2rem; }
    .field { margin-top: 0.6rem; }
    .field label { display: block; font-size: 0.9rem; margin-bottom: 0.25rem; }
    .field input {
      width: 100%;
      box-sizing: border-box;
      border: 1px solid #ccc;
      border-radius: 8px;
      padding: 0.55rem 0.6rem;
      font-size: 1rem;
    }
    .field select {
      width: 100%;
      box-sizing: border-box;
      border: 1px solid #ccc;
      border-radius: 8px;
      padding: 0.55rem 0.6rem;
      font-size: 1rem;
      background: #fff;
    }
    .save-btn {
      margin-top: 0.8rem;
      border: 1px solid #2f6fdd;
      background: #2f6fdd;
      color: #fff;
      border-radius: 8px;
      padding: 0.5rem 0.85rem;
      cursor: pointer;
      font-size: 0.95rem;
    }
    .ok { color: #117a2a; font-weight: 700; }
    .warn { color: #a85200; font-weight: 700; }
  </style>
</head>
<body>
  <div class='card'>
    <h1>{{HOSTNAME}} power console</h1>
    <p>WiFi mode: <code>{{MODE}}</code></p>
    <p>IP address: <code>{{IP}}</code></p>

    <div class='tabs'>
      <button class='tab-btn active' data-tab='power'>Power</button>
      <button class='tab-btn' data-tab='settings'>Settings</button>
    </div>

    <section id='tab-power' class='tab-panel active'>
      <p>Current PS state: <span id='psStateEmoji'>{{PS_STATE_EMOJI}}</span> <strong id='psStateLabel'>{{PS_STATE_LABEL}}</strong></p>
      <p>Control mode: <strong id='psModeLabel'>{{PS_MODE_TEXT}}</strong></p>
      <div class='field'>
        <button id='shortClickBtn' class='save-btn' type='button'>Short press (Power ON)</button>
        <button id='longClickBtn' class='save-btn' type='button'>Long press (Force OFF)</button>
      </div>
      <p id='psActionStatus'></p>
    </section>

    <section id='tab-settings' class='tab-panel'>
      <h3>Power Control</h3>

      <div class='field'>
        <label for='psMode'>PS control mode</label>
        <select id='psMode' name='psMode'>
          <option value='momentary'>Momentary switch (short/long pulse)</option>
          <option value='atx_ps_on'>ATX PS_ON (latched ON/OFF)</option>
        </select>
      </div>
     <button id='savePsModeBtn' class='save-btn' type='button'>Save mode</button>
      <div class='field'>
        <label for='shortMs'>Short press duration (ms)</label>
        <input id='shortMs' name='shortMs' type='number' min='50' max='2000' value='{{PS_SHORT_MS}}'>
      </div>
      <p id='psModeStatus'></p>
      <div class='field'>
        <label for='longMs'>Long press duration (ms)</label>
        <input id='longMs' name='longMs' type='number' min='500' max='10000' value='{{PS_LONG_MS}}'>
      </div>
      <button id='savePsConfigBtn' class='save-btn' type='button'>Save durations</button>
      <p id='psConfigStatus'></p>

      <h3 style='margin-top:1.2rem'>Network</h3>
      <p>Current SSID: <code>{{WIFI_SSID}}</code></p>
      <p>Current hostname: <code>{{HOSTNAME}}.local</code></p>
      <p>WoL target MAC: <code>{{WOL_MAC}}</code></p>
      <div class='field'>
        <label for='ssid'>New SSID (only when changing)</label>
        <input id='ssid' name='ssid' type='text' maxlength='32' placeholder='Leave empty to keep current'>
      </div>
      <div class='field'>
        <label for='password'>New password (only when changing SSID)</label>
        <input id='password' name='password' type='password' maxlength='63' placeholder='Leave empty for open Wi-Fi'>
      </div>
      <div class='field'>
        <label for='hostname'>Hostname (mDNS)</label>
        <input id='hostname' name='hostname' type='text' maxlength='32' pattern='[a-z0-9-]+' required>
      </div>
      <button id='saveWifiBtn' class='save-btn'>Save and restart</button>
      <p id='wifiSaveStatus'></p>
      <div class='field'>
        <label for='wifiTxPower'>Wi-Fi TX power (STA mode)</label>
        <select id='wifiTxPower' name='wifiTxPower'>
          <option value='20'>20 dBm (max)</option>
          <option value='17'>17 dBm</option>
          <option value='14'>14 dBm</option>
          <option value='10'>10 dBm</option>
          <option value='5'>5 dBm</option>
          <option value='0'>0 dBm (min)</option>
        </select>
      </div>
      <button id='saveTxPowerBtn' class='save-btn' type='button'>Save TX power</button>
      <p id='txPowerStatus'></p>

      <h3 style='margin-top:1.2rem'>Wake-on-LAN</h3>
      <div class='field'>
        <label for='wolMac'>Target MAC address</label>
        <input id='wolMac' name='wolMac' type='text' maxlength='17' placeholder='AA:BB:CC:DD:EE:FF'>
      </div>
      <button id='saveWolBtn' class='save-btn' type='button'>Save WoL target MAC</button>
      <p id='wolSaveStatus'></p>

      <h3 style='margin-top:1.2rem'>Arduino OTA</h3>
      <p>Current OTA state: <code>{{OTA_ENABLED_TEXT}}</code></p>
      <div class='field'>
        <label for='otaEnabled'>OTA enabled/disabled</label>
        <select id='otaEnabled' name='otaEnabled'>
          <option value='1'>Enabled (ON)</option>
          <option value='0'>Disabled (OFF)</option>
        </select>
      </div>
      <button id='saveOtaBtn' class='save-btn' type='button'>Save OTA setting (restart)</button>
      <p id='otaSaveStatus'></p>

      <h3 style='margin-top:1.2rem'>Firmware Update (Web OTA)</h3>
      <p>Select a compiled <code>.bin</code> file and upload it directly from your browser.</p>
      <div class='field'>
        <label for='fwFile'>Firmware file (.bin)</label>
        <input id='fwFile' name='fwFile' type='file' accept='.bin,application/octet-stream'>
      </div>
      <button id='uploadFwBtn' class='save-btn' type='button'>Upload firmware</button>
      <p id='fwUploadStatus'></p>

    </section>
  </div>

  <script>
    (function() {
      const tabButtons = Array.from(document.querySelectorAll('.tab-btn'));
      const panels = {
        power: document.getElementById('tab-power'),
        settings: document.getElementById('tab-settings'),
      };
      const saveButton = document.getElementById('saveWifiBtn');
      const saveStatus = document.getElementById('wifiSaveStatus');
      const shortClickBtn = document.getElementById('shortClickBtn');
      const longClickBtn = document.getElementById('longClickBtn');
      const psActionStatus = document.getElementById('psActionStatus');
      const psModeLabelEl = document.getElementById('psModeLabel');
      const psStateEmojiEl = document.getElementById('psStateEmoji');
      const psStateLabelEl = document.getElementById('psStateLabel');
      const shortMsInput = document.getElementById('shortMs');
      const longMsInput = document.getElementById('longMs');
      const psModeSelect = document.getElementById('psMode');
      const savePsModeBtn = document.getElementById('savePsModeBtn');
      const psModeStatus = document.getElementById('psModeStatus');
      const savePsConfigBtn = document.getElementById('savePsConfigBtn');
      const psConfigStatus = document.getElementById('psConfigStatus');
      const ssidInput = document.getElementById('ssid');
      const passwordInput = document.getElementById('password');
      const hostnameInput = document.getElementById('hostname');
      const wolMacInput = document.getElementById('wolMac');
      const saveWolBtn = document.getElementById('saveWolBtn');
      const wolSaveStatus = document.getElementById('wolSaveStatus');
      const otaEnabledSelect = document.getElementById('otaEnabled');
      const saveOtaBtn = document.getElementById('saveOtaBtn');
      const otaSaveStatus = document.getElementById('otaSaveStatus');
      const wifiTxPowerSelect = document.getElementById('wifiTxPower');
      const saveTxPowerBtn = document.getElementById('saveTxPowerBtn');
      const txPowerStatus = document.getElementById('txPowerStatus');
      const fwFileInput = document.getElementById('fwFile');
      const uploadFwBtn = document.getElementById('uploadFwBtn');
      const fwUploadStatus = document.getElementById('fwUploadStatus');

      hostnameInput.value = '{{HOSTNAME}}';
      wolMacInput.value = '{{WOL_MAC}}';
      otaEnabledSelect.value = '{{OTA_ENABLED}}';
      wifiTxPowerSelect.value = '{{WIFI_TX_POWER}}';
      psModeSelect.value = '{{PS_MODE}}';

      function psModeText(mode) {
        return mode === 'atx_ps_on' ? 'ATX PS_ON (latched)' : 'Momentary switch';
      }

      function updatePsActionUi() {
        const mode = psModeSelect.value;
        if (mode === 'atx_ps_on') {
          shortClickBtn.textContent = 'Power ON (Latch)';
          longClickBtn.textContent = 'Power OFF (Latch)';
        } else {
          shortClickBtn.textContent = 'Short press (Power ON)';
          longClickBtn.textContent = 'Long press (Force OFF)';
        }
        psModeLabelEl.textContent = psModeText(mode);
      }

      function switchTab(name) {
        tabButtons.forEach(function(btn) {
          const active = btn.getAttribute('data-tab') === name;
          btn.classList.toggle('active', active);
        });
        Object.keys(panels).forEach(function(key) {
          panels[key].classList.toggle('active', key === name);
        });
      }

      tabButtons.forEach(function(btn) {
        btn.addEventListener('click', function() {
          switchTab(btn.getAttribute('data-tab'));
        });
      });

      function refreshPsState() {
        fetch('/api/ps/status')
          .then(function(res) { return res.json(); })
          .then(function(data) {
            if (!data.ok) {
              return;
            }
            psStateEmojiEl.textContent = data.emoji || '⚫';
            psStateLabelEl.textContent = data.label || 'UNKNOWN';
          })
          .catch(function() {
          });
      }

      function startRestartCountdown(statusEl, totalMs) {
        const step = 1000;
        let remaining = Math.round(totalMs / step);

        function tick() {
          statusEl.textContent = 'Saved. Reloading in ' + remaining + 's...';
          statusEl.className = 'ok';
          if (remaining <= 0) {
            window.location.reload();
          } else {
            remaining -= 1;
            setTimeout(tick, step);
          }
        }

        tick();
      }

      function postForm(url, data) {
        const body = new URLSearchParams();
        Object.keys(data).forEach(function(key) {
          body.set(key, String(data[key]));
        });

        return fetch(url, {
          method: 'POST',
          headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
          body: body.toString()
        }).then(function(res) {
          return res.json().then(function(json) {
            return { ok: res.ok, data: json };
          });
        });
      }

      function uploadFirmware(file) {
        return new Promise(function(resolve, reject) {
          const form = new FormData();
          form.append('firmware', file, file.name);

          const xhr = new XMLHttpRequest();
          xhr.open('POST', '/api/fw/upload');

          xhr.upload.onprogress = function(event) {
            if (event.lengthComputable) {
              const percent = Math.min(100, Math.round((event.loaded / event.total) * 100));
              fwUploadStatus.textContent = 'Uploading... ' + percent + '%';
              fwUploadStatus.className = '';
            }
          };

          xhr.onload = function() {
            let body = {};
            try {
              body = JSON.parse(xhr.responseText || '{}');
            } catch (e) {
              body = {};
            }

            if (xhr.status >= 200 && xhr.status < 300 && body.ok) {
              resolve(body);
            } else {
              const message = body.message || ('Upload failed (HTTP ' + xhr.status + ')');
              reject(new Error(message));
            }
          };

          xhr.onerror = function() {
            reject(new Error('A communication error occurred.'));
          };

          xhr.send(form);
        });
      }

      function triggerPs(type) {
        shortClickBtn.disabled = true;
        longClickBtn.disabled = true;
        psActionStatus.textContent = 'Running...';
        psActionStatus.className = '';

        postForm('/api/ps/click', { type: type })
          .then(function(result) {
            if (result.ok && result.data.ok) {
              psActionStatus.textContent = 'PS action executed.';
              psActionStatus.className = 'ok';
            } else {
              psActionStatus.textContent = result.data.message || 'Failed to execute PS action.';
              psActionStatus.className = 'warn';
            }
          })
          .catch(function() {
            psActionStatus.textContent = 'A communication error occurred.';
            psActionStatus.className = 'warn';
          })
          .finally(function() {
            shortClickBtn.disabled = false;
            longClickBtn.disabled = false;
          });
      }

      shortClickBtn.addEventListener('click', function() {
        triggerPs('short');
      });

      longClickBtn.addEventListener('click', function() {
        triggerPs('long');
      });

      savePsConfigBtn.addEventListener('click', function() {
        const shortMs = Number(shortMsInput.value);
        const longMs = Number(longMsInput.value);

        if (!Number.isInteger(shortMs) || !Number.isInteger(longMs)) {
          psConfigStatus.textContent = 'Press durations must be integers.';
          psConfigStatus.className = 'warn';
          return;
        }

        if (shortMs < 50 || shortMs > 2000 || longMs < 500 || longMs > 10000 || longMs <= shortMs) {
          psConfigStatus.textContent = 'Short: 50-2000, Long: 500-10000, and Long must be greater than Short.';
          psConfigStatus.className = 'warn';
          return;
        }

        savePsConfigBtn.disabled = true;
        psConfigStatus.textContent = 'Saving...';
        psConfigStatus.className = '';

        postForm('/api/ps/config', {
          short_ms: shortMs,
          long_ms: longMs
        })
          .then(function(result) {
            if (result.ok && result.data.ok) {
              psConfigStatus.textContent = 'PS settings saved.';
              psConfigStatus.className = 'ok';
            } else {
              psConfigStatus.textContent = result.data.message || 'Failed to save PS settings.';
              psConfigStatus.className = 'warn';
            }
          })
          .catch(function() {
            psConfigStatus.textContent = 'A communication error occurred.';
            psConfigStatus.className = 'warn';
          })
          .finally(function() {
            savePsConfigBtn.disabled = false;
          });
      });

      psModeSelect.addEventListener('change', function() {
        updatePsActionUi();
      });

      savePsModeBtn.addEventListener('click', function() {
        savePsModeBtn.disabled = true;
        psModeStatus.textContent = 'Saving...';
        psModeStatus.className = '';

        postForm('/api/ps/mode', { mode: psModeSelect.value })
          .then(function(result) {
            if (result.ok && result.data.ok) {
              psModeStatus.textContent = 'PS mode saved.';
              psModeStatus.className = 'ok';
              if (result.data.mode) {
                psModeSelect.value = result.data.mode;
              }
              psModeLabelEl.textContent = result.data.mode_text || psModeText(psModeSelect.value);
              updatePsActionUi();
            } else {
              psModeStatus.textContent = result.data.message || 'Failed to save PS mode.';
              psModeStatus.className = 'warn';
            }
          })
          .catch(function() {
            psModeStatus.textContent = 'A communication error occurred.';
            psModeStatus.className = 'warn';
          })
          .finally(function() {
            savePsModeBtn.disabled = false;
          });
      });

      saveButton.addEventListener('click', function() {
        const ssid = ssidInput.value.trim();
        const password = passwordInput.value;
        const hostname = hostnameInput.value.trim().toLowerCase();

        if (ssid && password.length > 0 && password.length < 8) {
          saveStatus.textContent = 'Password must be at least 8 characters, or leave it empty.';
          saveStatus.className = 'warn';
          return;
        }

        if (!ssid && password.length > 0) {
          saveStatus.textContent = 'To change password, please also set SSID.';
          saveStatus.className = 'warn';
          return;
        }

        if (!/^[a-z0-9-]{1,32}$/.test(hostname) || hostname.startsWith('-') || hostname.endsWith('-')) {
          saveStatus.textContent = 'Hostname must be 1-32 chars: a-z / 0-9 / - (cannot start or end with -).';
          saveStatus.className = 'warn';
          return;
        }

        saveButton.disabled = true;
        saveStatus.textContent = 'Saving...';
        saveStatus.className = '';

        postForm('/api/wifi', {
          ssid: ssid,
          password: password,
          hostname: hostname
        })
          .then(function(result) {
            if (result.ok && result.data.ok) {
              startRestartCountdown(saveStatus, 10000);
            } else {
              saveStatus.textContent = result.data.message || 'Failed to save settings.';
              saveStatus.className = 'warn';
              saveButton.disabled = false;
            }
          })
          .catch(function() {
            saveStatus.textContent = 'A communication error occurred.';
            saveStatus.className = 'warn';
            saveButton.disabled = false;
          });
      });

      saveWolBtn.addEventListener('click', function() {
        const wolMac = wolMacInput.value.trim();
        const macPattern = /^([0-9A-Fa-f]{2}[:-]){5}[0-9A-Fa-f]{2}$/;

        if (!macPattern.test(wolMac)) {
          wolSaveStatus.textContent = 'Enter MAC in format: AA:BB:CC:DD:EE:FF';
          wolSaveStatus.className = 'warn';
          return;
        }

        saveWolBtn.disabled = true;
        wolSaveStatus.textContent = 'Saving...';
        wolSaveStatus.className = '';

        postForm('/api/wol', { wol_mac: wolMac })
          .then(function(result) {
            if (result.ok && result.data.ok) {
              wolSaveStatus.textContent = 'WoL target MAC saved.';
              wolSaveStatus.className = 'ok';
              wolMacInput.value = wolMac.toUpperCase().replace(/-/g, ':');
            } else {
              wolSaveStatus.textContent = result.data.message || 'Failed to save WoL settings.';
              wolSaveStatus.className = 'warn';
            }
          })
          .catch(function() {
            wolSaveStatus.textContent = 'A communication error occurred.';
            wolSaveStatus.className = 'warn';
          })
          .finally(function() {
            saveWolBtn.disabled = false;
          });
      });

      saveOtaBtn.addEventListener('click', function() {
        const enabled = otaEnabledSelect.value;
        saveOtaBtn.disabled = true;
        otaSaveStatus.textContent = 'Saving...';
        otaSaveStatus.className = '';

        postForm('/api/ota', { enabled: enabled })
          .then(function(result) {
            if (result.ok && result.data.ok) {
              startRestartCountdown(otaSaveStatus, 10000);
            } else {
              otaSaveStatus.textContent = result.data.message || 'Failed to save OTA settings.';
              otaSaveStatus.className = 'warn';
              saveOtaBtn.disabled = false;
            }
          })
          .catch(function() {
            otaSaveStatus.textContent = 'A communication error occurred.';
            otaSaveStatus.className = 'warn';
            saveOtaBtn.disabled = false;
          });
      });

      saveTxPowerBtn.addEventListener('click', function() {
        saveTxPowerBtn.disabled = true;
        txPowerStatus.textContent = 'Saving...';
        txPowerStatus.className = '';

        postForm('/api/wifi/txpower', { tx_power: wifiTxPowerSelect.value })
          .then(function(result) {
            if (result.ok && result.data.ok) {
              txPowerStatus.textContent = 'TX power saved and applied.';
              txPowerStatus.className = 'ok';
            } else {
              txPowerStatus.textContent = result.data.message || 'Failed to save TX power.';
              txPowerStatus.className = 'warn';
            }
          })
          .catch(function() {
            txPowerStatus.textContent = 'A communication error occurred.';
            txPowerStatus.className = 'warn';
          })
          .finally(function() {
            saveTxPowerBtn.disabled = false;
          });
      });

      uploadFwBtn.addEventListener('click', function() {
        const file = fwFileInput.files && fwFileInput.files[0];
        if (!file) {
          fwUploadStatus.textContent = 'Select a .bin file first.';
          fwUploadStatus.className = 'warn';
          return;
        }

        if (!/\.bin$/i.test(file.name)) {
          fwUploadStatus.textContent = 'Firmware file must end with .bin';
          fwUploadStatus.className = 'warn';
          return;
        }

        uploadFwBtn.disabled = true;
        fwFileInput.disabled = true;
        fwUploadStatus.textContent = 'Preparing upload...';
        fwUploadStatus.className = '';

        uploadFirmware(file)
          .then(function(result) {
            fwUploadStatus.textContent = result.message || 'Upload completed. Rebooting...';
            fwUploadStatus.className = 'ok';
            startRestartCountdown(fwUploadStatus, 12000);
          })
          .catch(function(error) {
            fwUploadStatus.textContent = error.message || 'Firmware upload failed.';
            fwUploadStatus.className = 'warn';
            uploadFwBtn.disabled = false;
            fwFileInput.disabled = false;
          });
      });

      updatePsActionUi();
      refreshPsState();
      setInterval(refreshPsState, 2000);
    })();
  </script>
</body>
</html>
)HTML";