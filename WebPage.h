#pragma once

const char webPage[] PROGMEM = R"HTML(<!doctype html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Hanukkiah</title>
  <style>
    :root { color-scheme: dark; font-family: system-ui, sans-serif; background: #10192b; color: #fff6e8; accent-color: #ffcb77; }
    * { box-sizing: border-box; }
    body { margin: 0; }
    main { max-width: 51rem; margin: 0 auto; padding: clamp(1rem, 5vw, 3rem); }
    h1 { margin: 0 0 1.3rem; font: 400 clamp(2.5rem, 8vw, 4.25rem)/1 Georgia, serif; }
    h2 { margin: 0 0 .75rem; font-size: 1.15rem; }
    section, form { margin-top: 1rem; padding: clamp(.85rem, 3vw, 1.25rem); border: 1px solid #3d4f6d; border-radius: 1rem; background: #19263d; }
    button, input, select { font: inherit; }
    button { min-height: 2.75rem; padding: .45rem .75rem; border: 1px solid #647696; border-radius: .55rem; background: #263955; color: inherit; cursor: pointer; }
    button:enabled:hover { background: #354e72; }
    button:focus-visible, input:focus-visible, select:focus-visible, a:focus-visible { outline: 2px solid #ffcb77; outline-offset: 3px; }
    button:disabled { cursor: default; }
    .modes { display: flex; gap: .5rem; }
    .modes button[aria-pressed="true"], #save { background: #ffcb77; color: #242132; font-weight: 650; }
    #save:enabled:hover { background: #ffda9d; }
    .hint, .location, #feedback, #schedule-status { color: #cbd6e8; }
    .hint, .location { margin: .45rem 0 0; font-size: .875rem; }
    #feedback, #schedule-status { margin: .8rem 0 0; }
    #feedback:empty { display: none; }
    .candles { display: grid; grid-template-columns: repeat(4, 1fr) auto repeat(4, 1fr); gap: .45rem; margin-top: .9rem; }
    .candles button { min-width: 0; padding-inline: .3rem; }
    .candles button[aria-pressed="true"] { background: #473721; color: #ffda9d; border-color: #ffcb77; }
    .candles button span { display: block; font-size: .875rem; }
    .shamash { border-color: #c89d62; }
    .settings { display: grid; grid-template-columns: minmax(0, 2fr) minmax(8rem, 1fr); gap: 1rem; margin-bottom: 1rem; }
    label { display: block; font-weight: 650; }
    .pwm { display: flex; align-items: center; gap: .7rem; margin-top: .5rem; }
    input[type="range"] { flex: 1; min-width: 0; }
    input[type="number"], #zip, #startup-mode { padding: .55rem; border: 1px solid #647696; border-radius: .5rem; background: #10192b; color: inherit; }
    input[type="number"] { width: 4.8rem; }
    #zip, #startup-mode { width: 100%; margin-top: .5rem; }
    label[for="startup-mode"] { margin-top: .8rem; }
    table { width: 100%; margin-top: 1rem; border-collapse: collapse; table-layout: fixed; font-size: .875rem; }
    th, td { padding: .65rem .25rem; text-align: left; vertical-align: top; border-bottom: 1px solid #3d4f6d; }
    th:first-child { width: 26%; }
    thead th { color: #cbd6e8; font-weight: 650; }
    tbody tr:last-child > * { border-bottom: 0; }
    .night-status { display: block; color: #ffcb77; font-size: .875rem; font-weight: 400; }
    a { color: #ffcb77; }
    @media (max-width: 42rem) {
      .candles { grid-template-columns: repeat(4, 1fr); }
      .shamash { grid-column: 1 / -1; grid-row: 1; }
    }
    @media (max-width: 29rem) { .settings { grid-template-columns: 1fr; } }
  </style>
</head>
<body>
  <main>
    <h1>Hanukkiah</h1>
    <section aria-labelledby="mode-label">
      <h2 id="mode-label">Mode</h2>
      <div class="modes" role="group" aria-labelledby="mode-label">
        <button data-mode="normal" aria-pressed="false" disabled>Normal</button>
        <button data-mode="manual" aria-pressed="false" disabled>Manual</button>
      </div>
      <p id="feedback" role="status">Connecting to the board&hellip;</p>
    </section>
    <section aria-labelledby="candles-label">
      <h2 id="candles-label">Candles</h2>
      <p id="candle-hint" class="hint"></p>
      <div class="candles">
        <button data-led="1" aria-label="Candle 1" aria-pressed="false" disabled>1 <span>Off</span></button>
        <button data-led="2" aria-label="Candle 2" aria-pressed="false" disabled>2 <span>Off</span></button>
        <button data-led="3" aria-label="Candle 3" aria-pressed="false" disabled>3 <span>Off</span></button>
        <button data-led="4" aria-label="Candle 4" aria-pressed="false" disabled>4 <span>Off</span></button>
        <button data-led="0" aria-label="Shamash" aria-pressed="false" class="shamash" disabled>Shamash <span>Off</span></button>
        <button data-led="5" aria-label="Candle 5" aria-pressed="false" disabled>5 <span>Off</span></button>
        <button data-led="6" aria-label="Candle 6" aria-pressed="false" disabled>6 <span>Off</span></button>
        <button data-led="7" aria-label="Candle 7" aria-pressed="false" disabled>7 <span>Off</span></button>
        <button data-led="8" aria-label="Candle 8" aria-pressed="false" disabled>8 <span>Off</span></button>
      </div>
    </section>
    <form id="settings">
      <h2>Settings</h2>
      <div class="settings">
        <div>
          <label for="pwm-number">PWM</label>
          <div class="pwm">
            <input id="pwm-slider" type="range" min="0" max="100" value="80" aria-label="PWM slider" disabled>
            <input id="pwm-number" type="number" min="0" max="100" value="80" required disabled>
          </div>
          <p class="hint">0 is full on. 100 is off.</p>
        </div>
        <div>
          <label for="zip">U.S. ZIP code</label>
          <input id="zip" type="text" inputmode="numeric" autocomplete="postal-code" pattern="[0-9]{5}" maxlength="5" disabled>
          <label for="startup-mode">Startup mode</label>
          <select id="startup-mode" disabled>
            <option value="normal">Normal (automatic)</option>
            <option value="manual">Manual</option>
          </select>
        </div>
      </div>
      <button id="save" disabled>Save settings</button>
      <p id="settings-feedback" class="hint" role="status"></p>
    </form>
    <section id="schedule" aria-labelledby="schedule-label">
      <h2 id="schedule-label">Lighting schedule</h2>
      <p id="location" class="location" hidden></p>
      <p id="schedule-status" role="status"></p>
      <table id="nights" hidden aria-label="Eight nights of Hanukkah">
        <thead><tr><th scope="col">Night</th><th scope="col">Lights on</th><th scope="col">Off at sunrise</th></tr></thead>
        <tbody></tbody>
      </table>
      <p class="hint">Times from <a href="https://www.hebcal.com/">Hebcal</a>. The shamash lights every night with candles 1 through that night’s number.</p>
    </section>
  </main>
  <script>
    const select = selector => document.querySelector(selector);
    const modes = [...document.querySelectorAll('[data-mode]')];
    const candles = [...document.querySelectorAll('[data-led]')];
    const slider = select('#pwm-slider');
    const number = select('#pwm-number');
    const zip = select('#zip');
    const startupMode = select('#startup-mode');
    const save = select('#save');
    const feedback = select('#feedback');
    const settingsFeedback = select('#settings-feedback');
    let state;
    let busy = false;
    let dirty = false;
    let requestId = 0;

    function setText(element, value) {
      if (element.textContent !== value) element.textContent = value;
    }

    async function request(path, fields) {
      const result = await fetch(path, fields ? {
        method: 'POST', headers: { 'X-Hanukkiah-Control': '1' }, body: new URLSearchParams(fields)
      } : { cache: 'no-store' });
      if (!result.ok) throw new Error(await result.text() || 'The board did not accept the request.');
      return result.json();
    }

    function renderSchedule() {
      const schedule = select('#schedule');
      schedule.hidden = state.mode === 'manual';
      if (schedule.hidden) return;
      setText(select('#schedule-status'), state.status);
      const location = select('#location');
      location.hidden = !state.location;
      setText(location, state.location ? `${state.location} · ${state.timeZone.replaceAll('_', ' ')}` : '');
      const table = select('#nights');
      table.hidden = !state.nights.length;
      if (table.hidden) return;
      const format = new Intl.DateTimeFormat(undefined, {
        timeZone: state.timeZone, weekday: 'short', month: 'short', day: 'numeric', hour: 'numeric', minute: '2-digit'
      });
      const next = state.nights.findIndex(night => state.now < night.lighting);
      const rows = state.nights.map((night, index) => {
        const row = document.createElement('tr');
        const heading = document.createElement('th');
        heading.scope = 'row';
        heading.textContent = `Night ${index + 1}`;
        if (state.activeNight === index + 1 || next === index) {
          const marker = document.createElement('span');
          marker.className = 'night-status';
          marker.textContent = state.activeNight === index + 1 ? 'Current' : 'Next';
          heading.append(marker);
        }
        row.append(heading);
        for (const timestamp of [night.lighting, night.sunrise]) {
          const cell = row.insertCell();
          const time = document.createElement('time');
          const date = new Date(timestamp * 1000);
          time.dateTime = date.toISOString();
          time.textContent = format.format(date);
          cell.append(time);
        }
        return row;
      });
      table.tBodies[0].replaceChildren(...rows);
    }

    function render() {
      const manual = state?.mode === 'manual';
      modes.forEach(button => {
        button.disabled = !state || busy;
        button.setAttribute('aria-pressed', String(button.dataset.mode === state?.mode));
      });
      candles.forEach(button => {
        const on = Boolean((state?.leds ?? 0) & (1 << button.dataset.led));
        button.disabled = !manual || busy;
        button.setAttribute('aria-pressed', String(on));
        setText(button.querySelector('span'), on ? 'On' : 'Off');
      });
      [slider, number, zip, startupMode, save].forEach(control => { control.disabled = !state || busy; });
      if (!state) return;
      setText(select('#candle-hint'), manual ? 'Select a candle to turn it on or off.' : 'The schedule controls the candles in Normal mode.');
      if (!dirty) {
        slider.value = number.value = state.pwm;
        zip.value = state.zip;
        startupMode.value = state.startupMode;
      }
      renderSchedule();
    }

    function messageFor(error) {
      return error instanceof TypeError ? 'Could not reach the board. Try again.' : error.message;
    }

    async function refresh() {
      if (busy) return;
      const id = ++requestId;
      try {
        const latest = await request('/api/state');
        if (id !== requestId) return;
        state = latest;
        setText(feedback, '');
      } catch (error) {
        if (id !== requestId) return;
        state = undefined;
        setText(feedback, messageFor(error));
      }
      render();
    }

    async function apply(path, fields, target = feedback) {
      if (busy) return;
      busy = true;
      ++requestId;
      setText(target, '');
      render();
      try {
        state = await request(path, fields);
        if (path === '/api/settings') {
          dirty = false;
          setText(target, 'Settings saved to flash.');
        }
      } catch (error) {
        setText(target, messageFor(error));
      } finally {
        busy = false;
        render();
      }
    }

    select('#settings').addEventListener('input', () => {
      dirty = true;
      setText(settingsFeedback, '');
    });
    slider.addEventListener('input', () => { number.value = slider.value; });
    number.addEventListener('input', () => { if (number.value) slider.value = number.value; });
    select('#settings').addEventListener('submit', event => {
      event.preventDefault();
      apply('/api/settings', { pwm: number.value, zip: zip.value, startupMode: startupMode.value }, settingsFeedback);
    });
    modes.forEach(button => button.addEventListener('click', () => apply('/api/mode', { mode: button.dataset.mode })));
    candles.forEach(button => button.addEventListener('click', () => apply('/api/led', {
      led: button.dataset.led, on: button.getAttribute('aria-pressed') === 'true' ? '0' : '1'
    })));

    refresh();
    setInterval(refresh, 4000);
  </script>
</body>
</html>)HTML";
