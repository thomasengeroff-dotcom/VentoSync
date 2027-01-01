// VentoSync HRV – https://github.com/thomasengeroff-dotcom/VentoSync
// Copyright (c) 2026 Thomas Engeroff
// SPDX-License-Identifier: GPL-3.0-or-later
//
// File:        page.test.mjs
// Description: Tests of the web dashboard page (dashboard.html) in a real browser.
// Created:     2026-12-26
// Modified:    2027-01-01

import assert from 'node:assert/strict';
import {createRequire} from 'node:module';
import fs from 'node:fs';
import zlib from 'node:zlib';
import {after, afterEach, before, beforeEach, test} from 'node:test';

import {FakeDevice, fixture, PAGE} from './fake_device.mjs';

// require() also finds a playwright outside the repository (NODE_PATH)
const require = createRequire(import.meta.url);
const {chromium} = require(process.env.PLAYWRIGHT_MODULE || 'playwright');

const MIN_COVERAGE = 90;  // percent of the page's script
/// Replaces the Chart.js CDN and keeps the charts for the tests.
const CHART_STUB = `window.CHARTS_MADE = [];
  window.Chart = class { constructor(ctx, cfg) { Object.assign(this, cfg); this.id = ctx.canvas.id; CHARTS_MADE.push(this); } update() {} };`;

let browser, context, page, device, errors;
const covered = new Uint8Array(PAGE.length);

before(async () => { browser = await chromium.launch({channel: process.env.BROWSER_CHANNEL}); });
after(async () => {
  await browser.close();
  const start = PAGE.lastIndexOf('<script>') + 8, end = PAGE.lastIndexOf('</script>');
  let total = 0, hit = 0;
  for (let i = start; i < end; i++) {
    if (/\s/.test(PAGE[i])) continue;
    total++;
    hit += covered[i];
  }
  const percent = 100 * hit / total;
  console.log(`Page script coverage: ${percent.toFixed(1)} %`);
  if (process.env.COVERAGE_DETAILS) {
    PAGE.slice(start, end).split('\n').reduce((pos, line) => {
      if (line.trim() && ![...line].some((_, i) => covered[pos + i])) console.log('  not run: ' + line.trim().slice(0, 120));
      return pos + line.length + 1;
    }, start);
  }
  if (![...process.argv, ...process.execArgv].some(a => a.startsWith('--test-name-pattern'))) assert.ok(percent >= MIN_COVERAGE, `below ${MIN_COVERAGE} %`);
});

beforeEach(async () => {
  device = new FakeDevice();
  await device.start();
  context = await browser.newContext({viewport: {width: 1200, height: 900}});
  page = await context.newPage();
  await page.route('https://cdn.jsdelivr.net/**', route => route.fulfill({contentType: 'text/javascript',
    headers: {'Access-Control-Allow-Origin': '*'}, body: CHART_STUB}));
  // The integrity hash belongs to the real library
  await page.route(device.url, async route => {
    const response = await route.fetch();
    route.fulfill({response, body: (await response.text()).replace(/integrity="[^"]*"/, m => m.replace(/./g, ' '))});
  });
  errors = [];
  page.on('pageerror', e => errors.push(String(e)));
  await page.coverage.startJSCoverage({resetOnNavigation: false});
});
afterEach(async () => {
  for (const script of await page.coverage.stopJSCoverage()) {
    if (script.url !== device.url || script.source.length < 10000) continue;
    const offset = PAGE.indexOf(script.source.slice(0, 200)), run = new Uint8Array(script.source.length);
    // Outer ranges first, inner ones refine them
    for (const f of script.functions) for (const r of f.ranges) run.fill(r.count > 0 ? 1 : 0, r.startOffset, r.endOffset);
    run.forEach((v, i) => { covered[offset + i] |= v; });
  }
  await context.close();
  device.stop();
  assert.deepEqual(errors, []);
});

const text = async id => (await page.locator('#' + id).innerText()).trim();
const visible = id => page.locator('#' + id).isVisible();
/// Waits until the page shows it (the page updates asynchronously).
async function eventually(check, expected) {
  let actual;
  for (let i = 0; i < 100; i++) {
    actual = await check();
    if (actual === expected) return;
    await new Promise(done => setTimeout(done, 50));
  }
  assert.equal(actual, expected);
}
const toast = message => page.locator('#toasts').getByText(message).first().waitFor({timeout: 9000});
async function open(state = {}) {
  Object.assign(device.state, state);
  await page.goto(device.url);
  await eventually(() => text('conn_label'), 'Live-Verbindung (Stream)');
  await page.locator('#luefter_modus option').first().waitFor({state: 'attached'});
  await openCards();
}
const openCards = () => page.evaluate(() => document.querySelectorAll('details').forEach(d => { d.open = true; }));
async function setNumber(id, value) {
  await page.locator('#' + id).fill(String(value));
  await page.locator('#' + id).blur();
}

// --- Display -----------------------------------------------------------------

test('shows the values of the device', async () => {
  await open();
  assert.equal(await text('val_room_co2'), '1200');
  assert.equal(await text('val_room_temperature'), '21.5');
  assert.equal(await text('val_room_humidity'), '48.0');
  assert.equal(await text('val_room_co2_bewertung'), device.state.room_co2_bewertung);
  assert.equal(await text('val_auto_status'), device.state.auto_status);
  assert.equal(await text('val_direction_display'), device.state.direction_display);
  assert.equal(await text('val_filter_change_alarm'), 'OK');
  assert.equal(await text('val_auto_room_rh'), '51.0 %');
  assert.equal(await text('val_wrg_gain'), '(+14.4 °C)');
  assert.equal(await text('sys_uptime'), '2 h 0 min');
  assert.equal(await text('sys_heap'), '176 KB (117 KB)');
  assert.equal(await text('sys_rssi'), '-58 dBm');
  assert.equal(await page.locator('#luefter_modus').inputValue(), 'Smart-Automatik');
  assert.equal(await text('label_fan_intensity'), '6');
  assert.ok(await visible('master_badge'));
  assert.equal(await page.title(), 'Wohnraumlüftung Dashboard');
});

test('missing and failed sensors clear the last value', async () => {
  await open();
  device.update({room_co2: null, room_temperature: null, room_humidity: null, temp_zuluft_wrg: null, auto_room_co2: null,
                 nox_index: null, sys: {version: '1.2.3', uptime_s: 90061}});
  await eventually(() => text('val_room_co2'), '--');
  for (const id of ['val_room_temperature', 'val_room_humidity', 'val_temp_zuluft_wrg', 'val_auto_room_co2', 'val_nox_index',
                    'sys_rssi', 'sys_heap', 'sys_reset']) assert.equal(await text(id), '--', id);
  assert.equal(await text('val_wrg_gain'), '');
  assert.equal(await text('sys_uptime'), '1 d 1 h 1 min');
  assert.ok(await visible('own_air_note'));
});

test('rows without special handling clear the last value too', async () => {
  const numbers = ['temperature', 'pressure', 'outdoor_humidity', 'outdoor_temp', 'temp_zuluft', 'temp_abluft',
                   'heat_recovery_efficiency', 'fan_rpm', 'filter_operating_days'];
  const texts = ['outdoor_temp_source', 'phase', 'device_id', 'floor_id', 'room_id'];
  await open({...Object.fromEntries(numbers.map(id => [id, 12.34])), ...Object.fromEntries(texts.map(id => [id, 'x']))});
  for (const id of numbers) assert.equal(await text('val_' + id), '12.3', id);
  for (const id of texts) assert.equal(await text('val_' + id), 'x', id);
  device.update({...Object.fromEntries(numbers.map(id => [id, null])), ...Object.fromEntries(texts.map(id => [id, '']))});
  await eventually(() => text('val_temperature'), '--');
  for (const id of [...numbers, ...texts]) assert.equal(await text('val_' + id), '--', id);
  device.update({fan_rpm: 0});
  await eventually(() => text('val_fan_rpm'), '0');  // zero is a value
});

test('state chips and warnings', async () => {
  await open();
  assert.match(await text('status_chips'), /Anwesenheit im Raum/);
  assert.doesNotMatch(await text('status_chips'), /Urlaub|Fenster|Klima|Filter|Kinder|Übersteuert/);
  device.update({vacation_active: true, window_guard: true, window_paused: true, auto_override_min: 25, hvac_enabled: true,
                 child_lock: true, filter_change_alarm: true, radar_presence: true, auto_reason: 'nox'});
  await eventually(() => text('val_filter_change_alarm'), 'ALARM');
  assert.doesNotMatch(await text('status_chips'), /bald fällig/);
  const chips = await text('status_chips');
  for (const part of ['Urlaubsmodus', 'Fenster offen – pausiert', 'Übersteuert – noch 25 min', 'Klima: Deaktiviert',
                      'Kindersicherung aktiv', 'Filterwechsel fällig', 'NOx-Stoßlüftung']) assert.ok(chips.includes(part), part);
  assert.match(await text('override_hint'), /noch 25 min/);
  assert.equal(await text('val_radar_presence'), 'Ja');
  device.update({window_paused: false, luefter_modus: 'Durchlüften', auto_reason: 'manuell'});
  await eventually(async () => (await text('status_chips')).includes('Sperre ignoriert'), true);
  assert.doesNotMatch(await text('status_chips'), /Übersteuert/);
  assert.equal(await text('override_hint'), '');
  assert.ok(!await visible('auto_room_vals'));
  assert.doesNotMatch(await text('status_chips'), /Frostschutz/);
  device.update({auto_reason: 'frostschutz', auto_status: 'Frostschutz (-3,2 °C außen): Durchlüften wechselt alle 15 min die Richtung → Stufe 4'});
  await eventually(async () => (await text('status_chips')).includes('Frostschutz aktiv'), true);
  assert.ok((await page.locator('body').innerText()).includes('wechselt alle 15 min die Richtung'));
  device.update({luefter_modus: 'Smart-Automatik', auto_reason: 'co2_intensivlueftung', auto_status: 'CO2-Intensivlüftung: 1250 ppm (Ziel 800) → Stufe 7'});
  await eventually(async () => (await text('status_chips')).includes('CO2-Intensivlüftung'), true);
  assert.doesNotMatch(await text('status_chips'), /Frostschutz/);
});

test('filter reminder before the change is due', async () => {
  await open({filter_change_soon: true});
  assert.equal(await text('val_filter_change_alarm'), 'Bald fällig');
  assert.match(await text('status_chips'), /Filter bald fällig/);
});

test('fan monitoring: chip and maintenance card', async () => {
  await open({fan_fault: false, fan_status: 'Nicht überwacht (Lüfter ohne Drehzahlsignal)'});
  assert.equal(await text('val_fan_status'), 'Nicht überwacht (Lüfter ohne Drehzahlsignal)');
  assert.doesNotMatch(await text('status_chips'), /Lüfter-Störung/);
  device.update({fan_fault: true, fan_status: 'Steht still oder kein Drehzahlsignal'});
  await eventually(async () => (await text('status_chips')).includes('Lüfter-Störung'), true);
  assert.equal(await text('val_fan_status'), 'Steht still oder kein Drehzahlsignal');
  assert.match(await page.locator('#val_fan_status').getAttribute('class'), /text-danger/);
  device.update({fan_fault: false, fan_status: 'In Ordnung'});
  await eventually(() => text('val_fan_status'), 'In Ordnung');
  assert.match(await page.locator('#val_fan_status').getAttribute('class'), /text-accent/);
});

test('failed sensor and humidity warning: chips and setting', async () => {
  await open({air_sensor_fault: false, climate_sensor_fault: false, humidity_alarm: false, humidity_alarm_threshold: 70});
  assert.doesNotMatch(await text('status_chips'), /ausgefallen|Hohe Luft/);
  assert.equal(await page.locator('#humidity_alarm_threshold').inputValue(), '70');
  device.update({air_sensor_fault: true, climate_sensor_fault: true, humidity_alarm: true});
  await eventually(async () => (await text('status_chips')).includes('Hohe Luftfeuchtigkeit'), true);
  const chips = await text('status_chips');
  for (const part of ['CO2-Sensor ausgefallen', 'Temperatur-/Feuchtesensor ausgefallen']) assert.ok(chips.includes(part), part);
});

test('outdoor temperature: corrected value, measured value and setting', async () => {
  await open({outdoor_temp: 5.1, outdoor_temp_source: 'Home Assistant', temp_zuluft: 9.6, temp_zuluft_wrg: 20.1, outdoor_sensor_share: 28});
  assert.equal(await text('val_outdoor_temp'), '5.1');
  assert.equal(await text('val_outdoor_temp_source'), 'Home Assistant');
  assert.equal(await text('val_temp_zuluft'), '9.6');
  assert.match(await text('val_wrg_gain'), /\+15\.0/);
  assert.equal(await page.locator('#outdoor_sensor_share').inputValue(), '28');
});

test('cards of the other devices; names cannot inject HTML', async () => {
  const [peer] = fixture('state').peers;
  peer.rpm = 2100;  // the simulated value depends on the moment of its last packet (fan ramp)
  await open({device_name: '<img src=x onerror="window.HACKED=1">', peers: [peer,
    {device_id: 3, master: false, mode_index: 7, speed: 0, age_s: 400, fresh: false, presence: false, window: true, ac: true, nox: true, phase_cfg: 'A'}]});
  const cards = page.locator('#peers_container > div');
  assert.equal(await cards.count(), 3);
  const [own, bath, third] = await cards.allInnerTexts();
  assert.match(own, /<img src=x/);
  assert.match(bath, /<b>Bad<\/b> & "Süd"/);
  for (const part of ['OUT', '950 ppm', '51.0 %', '20.5 °C', 'Mäßig', 'Automatik', '2100']) assert.ok(bath.includes(part), part);
  assert.match(bath, /PRÄSENZ|Präsenz/i);
  assert.match(third, /Unbekannt/);
  for (const part of [/Fenster offen/i, /Klima an/i, /NOx/i, /zuletzt vor 400 s/, /--/]) assert.match(third, part);
  assert.equal(await cards.nth(1).locator('a').getAttribute('href'), 'http://ventosync-000002.local/');
  assert.equal(await cards.nth(2).locator('a').count(), 0);
  assert.equal(await cards.nth(2).locator('[title^=Veraltet]').count(), 1);
  assert.equal(await page.title(), '<img src=x onerror="window.HACKED=1">');
  assert.equal(await page.evaluate(() => window.HACKED), undefined);
});

test('settings rows follow the equipment, badges the list of the device', async () => {
  device.state.voc_index = 123.4;
  delete device.state.nox_boost;
  delete device.state.nox_boost_threshold;
  await open();
  assert.equal(await text('val_voc_index'), '123');
  assert.match(await text('lbl_room_co2'), /Äquivalent/);
  assert.ok(await page.locator('[data-row=auto_co2_threshold]').isVisible());
  assert.ok(!await page.locator('[data-row=nox_boost]').isVisible());
  assert.ok(!await page.locator('[data-row=bt_proxy]').isVisible());
  assert.ok(await page.locator('[data-rw=auto_co2_threshold]').isVisible());
  assert.ok(!await page.locator('[data-rw=config_device_id]').isVisible());
  for (const [key, min, max] of [['co2_boost_start', '1000', '2000'], ['co2_boost_target', '600', '950'], ['co2_boost_duration', '30', '120']]) {
    assert.ok(await page.locator(`[data-rw=${key}]`).isVisible(), key);
    const boost = page.locator('#' + key);
    assert.deepEqual([await boost.getAttribute('min'), await boost.getAttribute('max')], [min, max]);
  }
  const input = page.locator('#auto_co2_threshold');
  assert.deepEqual([await input.getAttribute('min'), await input.getAttribute('max')], ['400', '2000']);
});

// --- Changing settings ----------------------------------------------------------

test('a change is sent and confirmed once the device shows it', async () => {
  await open();
  await page.locator('#luefter_modus').selectOption('Wärmerückgewinnung');
  await toast('Gespeichert: Lüfter Modus');
  await setNumber('auto_co2_threshold', 900);
  await toast('Gespeichert: CO2-Grenzwert');
  await page.locator('#child_lock').check();
  await toast('Gespeichert: Kindersicherung (Tasten sperren)');
  await setNumber('device_name', '  Büro  ');
  await toast('Gespeichert: Gerätename');
  assert.deepEqual(device.sets, [['luefter_modus', 'Wärmerückgewinnung'], ['auto_co2_threshold', '900'], ['child_lock', '1'],
                                 ['device_name', 'Büro']]);
  await eventually(() => text('hdr_title'), 'Büro');
});

test('night mode: settings and times', async () => {
  await open({night_enabled: false, night_level: 3, night_start: '22:00', night_end: '06:00'});
  for (const key of ['night_enabled', 'night_level', 'night_start', 'night_end']) {
    assert.ok(await page.locator(`[data-row=${key}]`).isVisible(), key);
    assert.ok(await page.locator(`[data-rw=${key}]`).isVisible(), key);
  }
  assert.equal(await page.locator('#night_start').inputValue(), '22:00');
  await page.locator('#night_enabled').check();
  await toast('Gespeichert: Nachtbetrieb aktiv');
  await setNumber('night_start', '21:30');
  await toast('Gespeichert: Beginn');
  await setNumber('night_end', '');
  await toast('Ende: bitte eine Uhrzeit eingeben');
  await setNumber('night_level', 6);
  await toast('Höchste Stufe: Wert außerhalb 1–5');
  assert.deepEqual(device.sets, [['night_enabled', '1'], ['night_start', '21:30']]);
  device.update({night_start: '23:15'});  // changed on another device of the room
  await eventually(() => page.locator('#night_start').inputValue(), '23:15');
});

test('a value the device does not take is reported', async () => {
  await open();
  device.ignoreSets = true;
  await setNumber('auto_co2_threshold', 900);
  await page.waitForTimeout(5100);
  device.update({});
  await toast('Nicht übernommen: CO2-Grenzwert (aktuell 1000)');
  await eventually(() => page.locator('#auto_co2_threshold').inputValue(), '1000');
});

test('invalid values are not sent', async () => {
  await open();
  await setNumber('auto_co2_threshold', 2001);
  await toast('CO2-Grenzwert: Wert außerhalb 400–2000');
  await setNumber('auto_co2_threshold', '');
  await setNumber('device_name', 'äöüäöüäöüäöüäöüä');  // 16 characters, 32 bytes
  await toast(/Gerätename: zu lang/);
  assert.deepEqual(device.sets, []);
});

test('rejected and failed requests are reported', async () => {
  await open();
  const answers = [[400, 'ungültiger Wert'], [403, 'Sicherheitsprüfung'], [503, 'Gerät ausgelastet'], [500, 'HTTP 500']];
  for (const [i, [status, message]] of answers.entries()) {
    device.setStatus = status;
    await setNumber('vent_timer', 10 + i);
    await toast(message);
  }
  await page.route('**/set', route => route.abort());
  await setNumber('vent_timer', 99);
  await toast('keine Verbindung zum Gerät');
});

test('the value being edited is not overwritten', async () => {
  await open();
  await page.locator('#auto_co2_threshold').focus();
  await page.locator('#auto_co2_threshold').fill('7');
  device.update({auto_co2_threshold: 1100, room_co2: 666});
  await eventually(() => text('val_room_co2'), '666');
  assert.equal(await page.locator('#auto_co2_threshold').inputValue(), '7');
});

test('fan level slider', async () => {
  await open();
  await page.locator('#fan_intensity_display').fill('9');
  await toast('Gespeichert: Lüfter Intensität');
  assert.deepEqual(device.sets, [['fan_intensity_display', '9']]);
  assert.equal(await text('label_fan_intensity'), '9');
});

test('buttons ask before they act', async () => {
  await open();
  let answer = false;
  const questions = [];
  page.on('dialog', d => { questions.push(d.message()); return answer ? d.accept() : d.dismiss(); });
  await page.locator('#btn_restart').click();
  await page.locator('#btn_filter_reset').click();
  assert.deepEqual(device.sets, []);
  answer = true;
  await page.locator('#btn_restart').click();
  await page.locator('#btn_filter_reset').click();
  await page.locator('#btn_force_discovery').click();  // harmless: no question
  await toast('Ausgeführt: Filterwechsel');
  await eventually(() => device.sets.length, 3);
  assert.equal(questions.length, 4);
});

test('firmware update without Home Assistant', async () => {
  const url = 'https://github.com/thomasengeroff-dotcom/VentoSync/releases/tag/v1.3.0';
  await open({update: {state: 'unknown', latest: '', url: '', error: false}});
  assert.match(await text('fw_text'), /Noch nicht nach Updates gesucht/);
  await page.locator('#btn_firmware_check').click();
  await toast('Ausgeführt: Suche nach Updates');
  device.update({update: {state: 'unknown', latest: '', url: '', error: true}});
  await eventually(async () => /Suche nach Updates ist fehlgeschlagen/.test(await text('fw_text')), true);
  device.update({update: {state: 'current', latest: '1.2.3', url: url, error: false}});
  await eventually(() => text('fw_text'), 'Die Firmware ist aktuell.');
  assert.ok(!await visible('btn_firmware_install'));
  // An available update never carries markup or script links into the page
  device.update({update: {state: 'available', latest: '<b id=evil>', url: 'javascript:alert(1)', error: false}});
  await page.locator('#btn_firmware_install').waitFor();
  assert.equal(await page.locator('#evil').count() + await page.locator('#fw_text a').count(), 0);
  // The error of an earlier attempt does not hide the new one
  device.update({update: {state: 'available', latest: '1.3.0', url: url, error: true}});
  await eventually(async () => /Installation ist fehlgeschlagen/.test(await text('fw_text')), true);
  assert.equal(await page.locator('#fw_text a').getAttribute('href'), url);

  let answer = false;
  page.on('dialog', d => answer ? d.accept() : d.dismiss());
  await page.locator('#btn_firmware_install').click();
  assert.deepEqual(device.sets, [['firmware_check', '1']]);
  answer = true;
  await page.locator('#btn_firmware_install').click();
  await eventually(async () => /Version 1.3.0 wird installiert/.test(await text('fw_text')), true);
  assert.deepEqual(device.sets.slice(1), [['firmware_install', '1']]);
  assert.ok(!await visible('btn_firmware_install') && !await visible('btn_firmware_check'));
  device.update({update: {state: 'installing', latest: '1.3.0', url: url, progress: 41.7, error: false}});
  await eventually(async () => (await text('fw_text')).includes('(42 %)'), true);
  // Restarted with the new firmware: the page of the old one is replaced
  const loaded = device.requests.filter(r => r === '/').length;
  device.update({sys: {...device.state.sys, version: '1.3.0'}, update: {state: 'current', latest: '1.3.0', url: url, error: false}});
  await eventually(() => device.requests.filter(r => r === '/').length, loaded + 1);
  await eventually(() => text('fw_text'), 'Die Firmware ist aktuell.');
});

test('no update box and no room key on a device that does not report them', async () => {
  delete device.state.update;
  delete device.state.room_key_custom;
  await open();
  assert.ok(!await visible('fw_box'));
  assert.ok(!await visible('room_key_box'));
});

test('room key: created, saved, never shown again', async () => {
  await open();
  assert.equal(await text('room_key_state'), 'Standard der Firmware');
  assert.ok(!await visible('btn_room_key_clear'));
  for (const bad of ['', 'zu kurz', 'ä'.repeat(17)]) {
    await page.locator('#room_key').fill(bad);
    await page.locator('#btn_room_key').click();
    await toast(/Raumschlüssel: bitte 12 bis 32 Zeichen/);
  }
  assert.deepEqual(device.sets, []);
  await page.getByRole('button', {name: 'Erzeugen'}).click();
  const key = await page.locator('#room_key').inputValue();
  assert.match(key, /^([A-HJ-NP-Z2-9]{4}-){3}[A-HJ-NP-Z2-9]{4}$/);
  await page.getByRole('button', {name: 'Erzeugen'}).click();
  assert.notEqual(await page.locator('#room_key').inputValue(), key);
  await page.locator('#room_key').fill(` ${key} `);
  await page.locator('#btn_room_key').click();
  await toast(/Raumschlüssel gespeichert/);
  assert.deepEqual(device.sets, [['room_key', key]]);
  assert.equal(await page.locator('#room_key').inputValue(), '');
  device.update({room_key_custom: true, room_key_mismatch: true});
  await eventually(() => text('room_key_state'), 'eigener Schlüssel');
  assert.match(await text('room_key_warn'), /anderen Raumschlüssel/);
  let answer = false;
  page.on('dialog', d => answer ? d.accept() : d.dismiss());
  await page.locator('#btn_room_key_clear').click();
  assert.equal(device.sets.length, 1);
  answer = true;
  await page.locator('#btn_room_key_clear').click();
  await toast('Raumschlüssel entfernt');
  assert.deepEqual(device.sets[1], ['room_key', '']);
});

// --- Connection -----------------------------------------------------------------

test('polls when the stream is refused', async () => {
  device.streaming = false;
  await page.goto(device.url);
  await eventually(() => text('conn_label'), 'Verbunden (Abfrage alle 2 s)');
  device.update({room_co2: 777});
  await eventually(() => text('val_room_co2'), '777');
  await openCards();
  await page.locator('#luefter_modus').selectOption('Aus');
  await toast('Gespeichert: Lüfter Modus');
});

test('waits for a device that is not ready yet', async () => {
  device.streaming = false;
  const meta = device.meta;
  device.meta = null;
  let refused = 0;
  await page.route('**/state', route => refused++ < 1 ? route.fulfill({status: 503, body: 'Not ready'}) : route.continue());
  await page.goto(device.url);
  await eventually(() => text('val_room_co2'), '1200');
  assert.equal(await page.locator('#luefter_modus option').count(), 0);
  device.meta = meta;
  await eventually(() => page.locator('#luefter_modus option').count(), 5);
});

test('shows a lost connection and recovers', async () => {
  await open();
  assert.ok(!await visible('conn_banner'));
  device.goOffline();
  await page.locator('#conn_banner').waitFor({timeout: 12000});
  assert.equal(await text('conn_label'), 'Keine Verbindung');
  assert.match(await text('conn_age'), /^\d+ s$/);
  device.online = true;
  device.state.room_co2 = 555;
  await page.locator('#conn_banner').waitFor({state: 'hidden', timeout: 12000});
  assert.equal(await text('val_room_co2'), '555');
});

test('an answer that stops after the headers does not block polling', async () => {
  device.streaming = false;
  await page.goto(device.url);
  await eventually(() => text('val_room_co2'), '1200');
  device.stall = '/state';
  const asked = () => device.requests.filter(r => r === '/state').length;
  const before = asked();
  await eventually(async () => asked() > before, true);
  device.stall = '';
  device.update({room_co2: 777});
  await page.waitForTimeout(4000);  // timeout of the stalled request
  await eventually(() => text('val_room_co2'), '777');
});

test('stalled /meta, /log and /history answers are asked for again', async () => {
  const asked = path => device.requests.filter(r => r === path).length;
  device.stall = '/meta';
  await page.goto(device.url);
  await eventually(() => asked('/meta'), 1);
  await page.waitForTimeout(5000);
  assert.equal(asked('/meta'), 1);  // large answers get 8 s
  device.stall = '';
  await page.waitForTimeout(3000);
  await eventually(() => page.locator('#luefter_modus option').count(), 5);
  for (const [path, load] of [['/log', 'loadLog(1)'], ['/history', 'loadHistory()']]) {
    device.stall = path;
    const start = Date.now();
    await page.evaluate(load);  // returns although the body never ends
    const took = Date.now() - start;
    assert.ok(took > 7000 && took < 10000, `${path}: ${took} ms`);
    device.stall = '';
  }
});

// --- Charts ---------------------------------------------------------------------

test('history charts and statistics', async () => {
  device.history = {interval_s: 300, age_s: 60, scale: {co2: 1, t: 10, rh: 10, level: 10, demand: 1000, eff: 10, t_out: 10, t_in: 10, t_sup: 10},
    series: {co2: [800, null, 1000], t: [200, 200, 200], rh: [500, 500, 500], level: [20, 30, 40], demand: [0, null, 500],
             eff: [null, null, null], t_out: [-50, 0, 50], t_in: [210, 210, 210], t_sup: [null, null, 170]}};
  await open();
  assert.match(await text('hist_note'), /Live/);
  await page.locator('[data-range="24"]').click();
  assert.match(await text('hist_note'), /vorhanden seit 15 min/);
  const [control, climate, hrv] = await page.evaluate(() => CHARTS_MADE.map(c => c.data.datasets.map(d => d.data)));
  assert.deepEqual(control, [[800, null, 1000], [2, 3, 4], [0, null, 50]]);
  assert.deepEqual(climate, [[20, 20, 20], [8.6, 8.6, 8.6], [50, 50, 50]]);  // 20 °C, 50 % = 8.6 g/m³
  assert.deepEqual(hrv[0], [-5, 0, 5]);
  const rows = await page.locator('#stats_body tr').allInnerTexts();
  assert.match(rows[0], /CO2\s+800 ppm\s+900 ppm\s+1000 ppm/);
  assert.ok(!rows.some(r => r.includes('Wirkungsgrad')));  // no values
  assert.match(await text('stats_span'), /15 min/);
  // The choice survives a reload
  await page.reload();
  await eventually(async () => /5-Minuten/.test(await text('hist_note')), true);
  await page.locator('[data-range=live]').click();
  assert.match(await text('hist_note'), /Live/);
});

test('no history yet, and a full day', async () => {
  device.history.series = Object.fromEntries(Object.keys(device.history.series).map(k => [k, []]));
  await open();
  await page.locator('[data-range="6"]').click();
  assert.match(await text('hist_note'), /Noch keine Verlaufsdaten/);
  assert.match(await text('stats_body'), /Noch keine Verlaufsdaten/);
  device.history.series = Object.fromEntries(Object.keys(device.history.series).map(k => [k, Array(288).fill(100)]));
  await page.reload();
  await eventually(async () => /letzte 24 h/.test(await page.locator('#stats_span').textContent()), true);
  const points = await page.evaluate(() => CHARTS_MADE[0].data.labels.length);
  assert.ok(points >= 70 && points <= 72, String(points));  // 6 h
});

test('works without internet (no chart library)', async () => {
  await page.unroute('https://cdn.jsdelivr.net/**');
  await page.route('https://cdn.jsdelivr.net/**', route => route.abort());
  await open();
  assert.match(await text('hist_note'), /Diagramme nicht verfügbar/);
  assert.equal(await text('val_room_co2'), '1200');
  await page.locator('[data-range="24"]').click();
});

// --- Room view, event log, Excel export --------------------------------------------

const lanes = () => page.evaluate(() => FLOW.lanes.map(l => ({id: l.id, v: l.v, target: l.target, angle: l.angle})));

test('room view: air flows as the units report', async () => {
  const [peer] = fixture('state').peers;
  await open({device_name: 'Süd', direction_display: 'Zuluft (Rein)', fan_intensity_display: 10, swap_s: 60, swap_left_s: 42,
              peers: [{...peer, name: '<b>Nord</b>', dir: 'out', speed: 4, fresh: true}, {...peer, device_id: 9, fresh: false}]});
  assert.equal(await text('flow_out'), '3.0 °C');
  assert.equal(await text('flow_in'), '21.5 °C');
  assert.match(await text('flow_lanes'), /Süd\s+Zuluft, Stufe 10 →\s+<b>Nord<\/b>\s+← Abluft, Stufe 4$/);
  assert.match(await page.locator('#flow').getAttribute('aria-label'), /Süd: Zuluft, Stufe 10. <b>Nord<\/b>: Abluft/);
  assert.match(await text('flow_swap_s'), /^(4[0-2]|3\d) s$/);
  await page.waitForFunction(() => FLOW.lanes[0].v > 0.6 && FLOW.lanes[1].v < -0.3);
  const drawn = await page.evaluate(() => {
    const c = document.getElementById('flow_canvas');
    return new Set(c.getContext('2d').getImageData(0, 0, c.width, c.height).data).size;
  });
  assert.ok(drawn > 50, 'nothing drawn');
  // The room turns: the units ramp through standstill
  device.update({direction_display: 'Abluft (Raus)', peers: [{...peer, dir: 'in', speed: 4}], swap_s: 900, swap_left_s: 840});
  await page.waitForFunction(() => FLOW.lanes[0].v < -0.6 && FLOW.lanes[1].v > 0.3);
  assert.equal(await text('flow_swap_s'), '14 min');
  // Off, alone, no sensors
  delete device.state.swap_s;
  device.update({luefter_modus: 'Aus', direction_display: 'Stillstand', peers: [], outdoor_temp: null, temp_zuluft: null, room_temperature: null, temp_abluft: null,
                 outdoor_humidity: null, room_humidity: null, auto_room_rh: null, room_co2: null, auto_room_co2: null,
                 heat_recovery_efficiency: null, temp_zuluft_wrg: null});
  await eventually(async () => /Süd\s+Stillstand$/.test(await text('flow_lanes')), true);
  assert.equal((await lanes())[0].target, 0);
  assert.equal(await text('flow_out') + await text('flow_in'), '');
  for (const id of ['flow_swap', 'm_co2', 'm_eff', 'm_sup']) assert.ok(!await visible(id), id);
  assert.equal(await text('m_fan_val'), 'Aus');
});

test('room view: phone, many units, reduced motion', async () => {
  const [peer] = fixture('state').peers;
  await page.setViewportSize({width: 360, height: 800});
  await page.emulateMedia({reducedMotion: 'reduce'});
  await open({peers: [2, 3, 4, 5, 6, 7, 8].map(id => ({...peer, device_id: id, name: ''}))});
  assert.equal((await lanes()).length, 6);
  assert.match(await text('flow_lanes'), /Gerät 6/);
  await page.locator('details').evaluateAll(all => all.forEach(d => { d.open = true; }));
  for (const spacing of ['normal', '0.8px']) {  // system fonts differ in width
    await page.evaluate(v => { document.body.style.letterSpacing = v; }, spacing);
    assert.equal(await page.evaluate(() => document.documentElement.scrollWidth), 360, spacing);
  }
  const [before] = await lanes();
  await page.waitForTimeout(300);
  assert.equal((await lanes())[0].angle, before.angle);  // a still picture between two states
});

test('key figures', async () => {
  await open();
  assert.equal(await text('m_co2_val'), '1200');
  assert.equal(await text('m_eff_val'), '80');
  assert.equal(await text('m_sup_val'), '17.4');
  assert.match(await text('m_sup_note'), /draußen 3.0/);
  assert.match(await text('m_fan_rpm'), /von 10, 1472 U\/min/);
  device.update({voc_index: 120});
  await eventually(() => text('m_co2_label'), 'CO2-Äquivalent (VOC)');
  device.update({room_co2: null, auto_room_co2: 900});  // value of another unit
  await eventually(() => text('m_co2_val'), '900');
});

const EVENTS = [{t: 0, k: 'boot', v: 0}, {t: 5, k: 'peer', v: 2}, {t: 100, k: 'peer', v: -3}, {t: 200, k: 'reason', v: 'feuchte', l: 4, m: 64},
                {t: 300, k: 'reason', v: 'neu<b>', l: 3}, {t: 86500, k: 'window', v: 1}, {t: 86600, k: 'window', v: 0}, {t: 86700, k: 'vacation', v: 1},
                {t: 86800, k: 'vacation', v: 0}, {t: 86900, k: 'filter', v: 1}, {t: 87000, k: 'filter', v: 0}, {t: 87100, k: 'wifi', v: 0},
                {t: 87200, k: 'wifi', v: 1}, {t: 87210, k: 'fan', v: 1}, {t: 87220, k: 'fan', v: 0}, {t: 87230, k: 'sensor', v: 1}, {t: 87240, k: 'sensor', v: -2}, {t: 87250, k: 'humid', v: 1}, {t: 87260, k: 'humid', v: 0}, {t: 87300, k: 'mode', v: 1}, {t: 260000, k: 'reason', v: 'co2', l: 5, m: 1150}];

test('event log: newest first, grouped by day, refreshed on new events', async () => {
  device.log = {now_s: 260060, total: 21, events: EVENTS};
  await open({log_total: 21});
  await eventually(async () => /CO2 erhöht/.test(await text('log_list')), true);
  let rows = await page.locator('#log_list li:has(time)').allInnerTexts();
  assert.equal(rows.length, 8);
  assert.match(rows[0], /CO2 erhöht 1150 ppm, Stufe 5/);
  assert.match(rows[1], /Modus Wärmerückgewinnung/);
  assert.equal(await text('log_more'), 'Alle 21 anzeigen');
  await page.locator('#log_more').click();
  rows = await page.locator('#log_list li:has(time)').allInnerTexts();
  assert.equal(rows.length, 21);
  const all = rows.join('|');
  for (const part of ['Gerät gestartet Einschalten', '<b>Bad</b> & "Süd" verbunden', 'Gerät 3 nicht mehr erreichbar', 'Feuchte erhöht 64 %, Stufe 4', 'neu<b> Stufe 3',
                      'Fenster geöffnet', 'Fenster geschlossen', 'Urlaubsmodus gestartet', 'Urlaubsmodus beendet', 'Filterwechsel fällig',
                      'Filterwechsel bestätigt', 'WLAN getrennt', 'WLAN wieder verbunden', 'Lüfter-Störung', 'Lüfter läuft wieder', 'CO2-Sensor ausgefallen',
                      'Temperatur-/Feuchtesensor liefert wieder Werte', 'Hohe Luftfeuchtigkeit', 'Luftfeuchtigkeit wieder in Ordnung']) assert.ok(all.includes(part), part);
  assert.ok(await page.locator('#log_list li:not(:has(time))').count() >= 3);  // day headings
  await page.locator('#log_more').click();
  assert.equal(await page.locator('#log_list li:has(time)').count(), 8);
  const asked = () => device.requests.filter(r => r === '/log').length;
  const before = asked();
  device.update({room_co2: 1});
  await eventually(() => text('val_room_co2'), '1');
  assert.equal(asked(), before);  // only when something happened
  device.log = {now_s: 260100, total: 22, events: [...EVENTS, {t: 260100 - 86400, k: 'mode', v: 9}]};
  device.update({log_total: 22});
  await eventually(async () => /Modus 9/.test(await text('log_list')), true);
  assert.match(await text('log_list'), /Gestern/);
});

test('event log and history are read again after a restart with the same event count', async () => {
  device.log = {now_s: 5000, total: 1, events: [{t: 10, k: 'mode', v: 8}]};
  await open({log_total: 1, sys: {...device.state.sys, uptime_s: 5000}});
  await eventually(async () => /Modus 8/.test(await text('log_list')), true);
  const asked = path => device.requests.filter(r => r === path).length;
  await eventually(() => asked('/history'), 1);
  device.update({room_co2: 1, sys: {...device.state.sys, uptime_s: 5001}});
  await eventually(() => text('val_room_co2'), '1');
  assert.deepEqual([asked('/log'), asked('/history')], [1, 1]);
  device.log = {now_s: 20, total: 1, events: [{t: 2, k: 'mode', v: 9}]};
  device.update({sys: {...device.state.sys, uptime_s: 20}});
  await eventually(async () => /Modus 9/.test(await text('log_list')), true);
  assert.doesNotMatch(await text('log_list'), /Modus 8/);
  await eventually(() => asked('/history'), 2);
  device.update({room_co2: 2, sys: {...device.state.sys, uptime_s: 21}});
  await eventually(() => text('val_room_co2'), '2');
  assert.deepEqual([asked('/log'), asked('/history')], [2, 2]);  // once per restart
});

test('event log: a failed request is repeated', async () => {
  let failed = 0;
  await page.route('**/log', route => failed++ < 1 ? route.fulfill({status: 500, body: ''}) : route.continue());
  await open();
  await page.waitForTimeout(5200);
  device.update({});
  await eventually(async () => /Gerät gestartet/.test(await text('log_list')), true);
});

/// Files of an uncompressed ZIP; checks the checksums.
function unzip(buffer) {
  const files = {};
  for (let at = 0; buffer.readUInt32LE(at) === 0x04034b50;) {
    const size = buffer.readUInt32LE(at + 18), name = at + 30, data = name + buffer.readUInt16LE(at + 26);
    const content = buffer.subarray(data, data + size);
    assert.equal(zlib.crc32(content), buffer.readUInt32LE(at + 14));
    files[buffer.toString('utf8', name, data)] = content.toString('utf8');
    at = data + size;
  }
  return files;
}

test('Excel export', async () => {
  device.history = {interval_s: 300, age_s: 60, scale: device.history.scale,
    series: {co2: [800, null, 1000], t: [200, 200, 215], rh: [500, 500, 500], level: [20, 30, 40], demand: [0, null, 500],
             eff: [null, null, null], t_out: [-50, 0, 50], t_in: [210, 210, 210], t_sup: [null, null, 170]}};
  await open({device_name: 'Büro <1> & Süd'});
  const [download] = await Promise.all([page.waitForEvent('download'), page.locator('#btn_export').click()]);
  assert.match(download.suggestedFilename(), /^VentoSync Buero 1  Sued \d{4}-\d\d-\d\d\.xlsx$/);
  const files = unzip(fs.readFileSync(await download.path()));
  assert.match(files['xl/workbook.xml'], /name="Messwerte".*name="Statistik".*name="Ereignisse".*name="Gerät"/);
  const rows = files['xl/worksheets/sheet1.xml'].match(/<row.*?<\/row>/g);
  assert.equal(rows.length, 4);
  assert.match(rows[0], /Zeit.*CO2 \(ppm\).*Raumtemperatur \(°C\).*Außenluft/);
  const cells = rows[3].match(/<v>[^<]*<\/v>|<c\/>/g).map(c => c === '<c/>' ? null : Number(c.slice(3, -4)));
  assert.deepEqual(cells.slice(1), [1000, 21.5, 50, 9.4, 4, 50, null, 5, 17, 21]);
  // Excel counts days since 1899-12-30, local time
  const shown = new Date((cells[0] - 25569) * 86400000), now = new Date(Date.now() - 60000 - new Date().getTimezoneOffset() * 60000);
  assert.ok(Math.abs(shown - now) < 10000);
  assert.match(rows[2], /<c\/>/);  // no value, not 0
  assert.match(files['xl/worksheets/sheet3.xml'], /Gerät gestartet/);
  assert.match(files['xl/worksheets/sheet4.xml'], /Büro &lt;1&gt; &amp; Süd/);
  // Well-formed for a strict parser
  const broken = await page.evaluate(f => Object.keys(f).filter(k => new DOMParser().parseFromString(f[k], 'text/xml').querySelector('parsererror')), files);
  assert.deepEqual(broken, []);
});

test('Excel export without values says why', async () => {
  device.history.series = Object.fromEntries(Object.keys(device.history.series).map(k => [k, []]));
  await open();
  await page.locator('#btn_export').click();
  await toast(/Noch keine Messwerte/);
});

// --- Setup wizard ---------------------------------------------------------------

const next = () => page.locator('#wiz_next').click();
const title = () => text('wiz_title');
async function openNew(changes = {}) {
  device.state = fixture('state_new');
  await open(changes);
}

test('wizard: opens only on a device that is not set up', async () => {
  await open();
  assert.ok(!await visible('wiz'));
  await openNew({config_room_id: 3});  // configured before the wizard existed
  assert.ok(!await visible('wiz'));
  await openNew();
  assert.ok(await visible('wiz'));
  await page.keyboard.press('Escape');
  assert.ok(!await visible('wiz'));
  await page.reload();
  await page.locator('#wiz').waitFor();
  await page.locator('#wiz_alt').click();
  await page.locator('#wiz').waitFor({state: 'hidden'});
  assert.deepEqual(device.sets, [['setup_done', '1']]);
});

test('wizard: second device of a room', async () => {
  const [peer] = fixture('state').peers;
  await openNew({peers: []});
  await next();
  assert.equal(await title(), 'Raum zuordnen');
  await page.locator('#wiz_room').fill('0');
  await next();
  assert.match(await text('wiz_err'), /Raum-ID: bitte einen Wert von 1 bis 10/);
  assert.equal(await title(), 'Raum zuordnen');
  await page.locator('#wiz_room').fill('2');
  await page.locator('#wiz_room_key').fill('zu kurz');
  await next();
  assert.match(await text('wiz_err'), /Raumschlüssel: bitte 12 bis 32/);
  await page.locator('#wiz_room_key').fill('K7QM-3XFP-9TRW-2HND');
  device.onSet = key => { if (key === 'room_key') device.update({room_key_custom: true, room_key_mismatch: true}); };
  await next();
  await eventually(title, 'Gerät im Raum');
  assert.match(await text('wiz_scan'), /Suche Geräte in Stockwerk 1, Raum 2/);
  assert.ok(await page.locator('#wiz_next').isDisabled());
  // The Master of the room answers
  device.update({peers: [{...peer, device_id: 1, master: true, phase_cfg: 'A', name: 'Süd'}]});
  await page.locator('#wiz_dev_msg').getByText('ID 1 ist im Raum bereits vergeben').waitFor();
  await page.locator('#wiz_next:not([disabled])').waitFor({timeout: 12000});
  assert.match(await text('wiz_scan'), /1 weiteres Gerät/);
  assert.match(await text('wiz_dev_msg'), /anderen Raumschlüssel/);
  assert.equal(await page.locator('#wiz_dev').inputValue(), '2');  // free ID, other phase
  assert.match(await page.locator('#wiz_phase').inputValue(), /Phase B/);
  await page.locator('#wiz_dev').fill('1');
  assert.ok(await page.locator('#wiz_next').isDisabled());  // never two devices with one ID
  await page.locator('#wiz_dev').fill('2');
  await page.locator('#wiz_fan_type').selectOption('ebm-papst AxiRev 126');
  await page.locator('#wiz_name').fill('Büro');
  device.onSet = key => { if (key === 'config_device_id') device.update({is_master: false}); };
  await next();
  await eventually(title, 'Betrieb & Smart-Automatik');
  assert.deepEqual(device.sets, [['room_key', 'K7QM-3XFP-9TRW-2HND'], ['config_room_id', '2'], ['config_device_id', '2'], ['config_phase', 'Phase B (Startet mit Abluft)'],
                                 ['fan_type', 'ebm-papst AxiRev 126'], ['device_name', 'Büro'], ['force_discovery', '1']]);
  // The Master's settings arrive: shown, and not sent back
  device.update({auto_co2_threshold: 850, automatik_max_luefterstufe: 5});
  await eventually(() => page.locator('#wiz_auto_co2_threshold').inputValue(), '850');
  assert.match(await text('wiz_role'), /kommen vom Master/);
  const sent = device.sets.length;
  await next();
  await eventually(title, 'Weitere Funktionen');
  assert.equal(device.sets.length, sent);
  await page.locator('#wiz_child_lock').check();
  await page.locator('#wiz_night_enabled').check();
  await page.locator('#wiz_night_end').fill('07:00');
  await next();
  await eventually(title, 'Einrichtung abgeschlossen');
  const summary = await text('wiz_summary');
  for (const part of ['1 / 2', 'eigener Schlüssel', '850 ppm', '07:00', 'AxiRev', 'Büro', 'an']) assert.ok(summary.includes(part), part);
  await next();
  await toast('Einrichtung abgeschlossen');
  assert.ok(!await visible('wiz'));
  assert.deepEqual(device.sets.slice(sent), [['night_enabled', '1'], ['night_end', '07:00'], ['child_lock', '1'], ['setup_done', '1']]);
});

test('wizard: single device, defaults and failures', async () => {
  await openNew({peers: [], auto_co2_threshold: 700, luefter_modus: 'Aus'});
  await next();
  await next();  // room unchanged: only searches
  await eventually(title, 'Gerät im Raum');
  await page.locator('#wiz_next:not([disabled])').waitFor({timeout: 12000});
  assert.match(await text('wiz_scan'), /Keine weiteren Geräte/);
  assert.match(await text('wiz_dev_msg'), /wird der Master/);
  await page.locator('#wiz_dev').fill('4');
  await eventually(async () => /kein Master/.test(await text('wiz_dev_msg')), true);
  await page.locator('#wiz_dev').fill('1');
  await page.locator('#wiz_rescan').click();
  assert.match(await text('wiz_scan'), /Suche Geräte/);
  await page.locator('#wiz_next:not([disabled])').waitFor({timeout: 12000});
  await next();
  await eventually(title, 'Betrieb & Smart-Automatik');
  assert.deepEqual(device.sets, [['force_discovery', '1'], ['force_discovery', '1']]);
  await page.locator('#wiz_auto_humidity_threshold').fill('101');
  await next();
  assert.match(await text('wiz_err'), /von 40 bis 100/);
  await page.getByRole('button', {name: /Standard|Werk/}).click();
  assert.equal(await page.locator('#wiz_auto_co2_threshold').inputValue(), '1000');
  assert.equal(await page.locator('#wiz_luefter_modus').inputValue(), 'Smart-Automatik');
  device.setStatus = 503;
  await next();
  await toast('Gerät ausgelastet');
  assert.equal(await title(), 'Betrieb & Smart-Automatik');  // nothing is skipped silently
  device.setStatus = 200;
  await next();
  await eventually(title, 'Weitere Funktionen');
  await page.locator('#wiz_back').click();
  assert.equal(await title(), 'Betrieb & Smart-Automatik');
  assert.deepEqual(device.sets.slice(2), [['luefter_modus', 'Smart-Automatik'], ['auto_co2_threshold', '1000']]);
});

// --- Comfort wizard --------------------------------------------------------------

const cwText = id => text('cw_' + id);
const cwNext = () => page.locator('#cw_next').click();
const cwSlide = (key, value) => page.locator('#cw_v_' + key).fill(String(value));
const cwStart = async state => {
  await open(state);
  await page.getByRole('button', {name: 'Assistent starten'}).click();
};
const cwJump = title => page.locator('#cw_body').getByRole('button', {name: title}).click();

test('comfort wizard: every step explains, shows and sets its function', async () => {
  await cwStart();
  assert.equal(await cwText('title'), 'Komfortfunktionen einrichten');
  assert.match(await cwText('body'), /Lüfterstufen\s+Stufe 2 bis 7/);
  await cwNext();
  const seen = new Set();
  for (let i = 1; await visible('cw_fig'); i++) {
    seen.add(await cwText('title'));
    assert.match(await cwText('progress'), new RegExp(`${i} von 15$`));
    assert.ok(await page.locator('#cw_fig svg').count() > 0);
    assert.ok(await page.locator('#cw_body [data-cw-row]').count() > 0);
    assert.doesNotMatch(await cwText('body') + await page.locator('#cw_fig').innerHTML(), /undefined|NaN|null/, await cwText('title'));
    assert.equal(await cwText('next'), 'Weiter');
    await cwNext();
  }
  assert.equal(seen.size, 15);
  assert.equal(await cwText('title'), 'Fertig, alles eingestellt');
  assert.deepEqual(device.sets, []);  // nothing touched, nothing sent
  await cwNext();
  assert.ok(!await visible('cw'));
});

test('comfort wizard: night mode', async () => {
  await cwStart();
  await cwJump('Nachtbetrieb');
  assert.ok(!await page.locator('#cw_v_night_level').isVisible());  // the details follow the switch
  await page.locator('#cw_v_night_enabled').check();
  await page.locator('#cw_v_night_end').fill('07:00');
  await cwSlide('night_level', 2);
  assert.match(await page.locator('#cw_fig').textContent(), /höchstens Stufe 2/);
  device.update({room_co2: 900});  // a new state keeps the edited values
  await eventually(() => text('val_room_co2'), '900');
  assert.equal(await cwText('v_night_level_out'), '2');
  await page.locator('#cw_v_night_end').fill('22:00');
  assert.match(await cwText('hint'), /ohne Wirkung/);
  await page.locator('#cw_v_night_end').fill('');
  await cwNext();
  await toast('bitte eine Uhrzeit eingeben');
  assert.equal(await cwText('title'), 'Nachtbetrieb');  // nothing is skipped silently
  await page.locator('#cw_v_night_end').fill('07:00');
  assert.equal(await cwText('next'), 'Speichern & weiter');
  await cwNext();
  await eventually(() => cwText('title'), 'Stufe von Hand wählen');
  assert.deepEqual(device.sets.sort(), [['night_enabled', '1'], ['night_end', '07:00'], ['night_level', '2']]);
  await page.locator('#cw_home').click();
  assert.match(await cwText('body'), /Nachtbetrieb geändert\s+22:00 bis 07:00 Uhr, höchstens Stufe 2/);
});

test('comfort wizard: buttons, default value, unsaved changes', async () => {
  await cwStart({auto_co2_threshold: 800});
  await cwJump('Frische Luft nach CO2');
  await page.getByRole('button', {name: 'CO2-Grenzwert erhöhen'}).click();
  assert.equal(await cwText('v_auto_co2_threshold_out'), '801 ppm');
  await page.getByRole('button', {name: 'CO2-Grenzwert verringern'}).click();
  assert.equal(await cwText('next'), 'Weiter');  // back at the value of the device
  await page.getByRole('button', {name: 'Standard: 1000 ppm'}).click();
  assert.equal(await page.locator('#cw_v_auto_co2_threshold').inputValue(), '1000');
  const asked = [];
  let accept = false;
  page.on('dialog', d => { asked.push(d.message()); return accept ? d.accept() : d.dismiss(); });
  await page.keyboard.press('Escape');
  assert.ok(await visible('cw'));
  accept = true;
  await page.locator('#cw_back').click();
  assert.equal(await cwText('title'), 'Lüfterstufen');
  assert.equal(asked.length, 2);
  await page.keyboard.press('Escape');
  assert.ok(!await visible('cw'));
  assert.deepEqual(device.sets, []);
});

test('comfort wizard: hints for the mode, missing sensors and odd values', async () => {
  await cwStart({luefter_modus: 'Aus', auto_room_co2: null, hvac_enabled: true, child_lock: true, vent_timer: 0,
                 ignore_window_guard: true, auto_presence_slider: -1, co2_boost_start: 1000});
  await cwJump('CO2-Intensivlüftung');
  assert.match(await cwText('hint'), /nur in der Smart-Automatik. Gerade läuft: Aus[^]*Startwert liegt nicht über/);
  await page.getByRole('button', {name: 'Smart-Automatik einschalten'}).click();
  await eventually(async () => /Gerade läuft/.test(await cwText('hint')), false);
  assert.match(await cwText('hint'), /kein Gerät einen CO2-Wert/);
  assert.deepEqual(device.sets, [['luefter_modus', 'Smart-Automatik']]);
  await page.locator('#cw_home').click();
  assert.match(await cwText('body'), /−1 Stufe\s[^]*ohne Zeitbegrenzung[^]*dieses Gerät läuft weiter/);
  await cwJump('Klima-Koordination');
  await cwSlide('hvac_emergency_co2', 1200);
  assert.match(await cwText('hint'), /mindestens 100 ppm/);
  await cwSlide('hvac_emergency_co2', 1500);
  assert.equal(await cwText('hint'), '');
  for (const [title, picture] of [['Durchlüften mit Timer', /Du schaltest um/], ['Kindersicherung', /Gesperrt/], ['Fenstersperre', /Dieses Gerät läuft weiter/]]) {
    await page.locator('#cw_home').click();
    await cwJump(title);
    assert.match(await cwText('fig'), picture);
  }
  await cwNext();
  await page.locator('#cw_v_vacation_mode').selectOption('Aus');
  assert.match(await cwText('hint'), /gar nicht gelüftet/);
});

test('comfort wizard: fits a small phone, leaves out what the device does not have', async () => {
  await page.setViewportSize({width: 340, height: 700});
  delete device.state.nox_index;
  delete device.state.night_enabled;
  for (const key of ['night_start', 'night_end', 'night_level', 'humidity_alarm_threshold']) delete device.state[key];
  await cwStart();
  for (let i = await page.evaluate(() => cwSteps().length); i >= 0; i--) {
    await page.evaluate(n => cwGo(n), i);
    assert.doesNotMatch(await cwText('title'), /NOx|Nacht/);
    assert.ok(await page.evaluate(() => { const el = document.getElementById('cw'); return el.scrollWidth <= el.clientWidth; }), await cwText('title'));
  }
});

// --- Transfer of the settings ----------------------------------------------------

const trText = id => text('tr_' + id);
const trOpenFile = async (content, name = 'x.json') => {
  await page.locator('#btn_tr_import').click();
  await page.locator('#tr_file').setInputFiles({name, mimeType: 'application/json', buffer: Buffer.from(typeof content === 'string' ? content : JSON.stringify(content))});
};
const trFile = (settings, more) => ({ventosync: 'settings', format: 1, name: 'Schlafzimmer', settings, ...more});

test('transfer: the file holds the settings, never identity, equipment, mode or keys', async () => {
  await open({device_name: 'Schlafzimmer/Nord'});
  await page.locator('#btn_tr_export').click();
  assert.match(await trText('body'), /Smart-Automatik 11[^]*Nachtbetrieb 4/);
  const [download] = await Promise.all([page.waitForEvent('download'), page.locator('#tr_save').click()]);
  assert.match(download.suggestedFilename(), /^VentoSync Einstellungen SchlafzimmerNord \d{4}-\d\d-\d\d\.json$/);
  const file = JSON.parse(fs.readFileSync(await download.path(), 'utf8'));
  assert.equal(file.name, 'Schlafzimmer/Nord');
  for (const key of device.meta.room_wide) assert.equal(key in file.settings, key !== 'luefter_modus', key);  // nothing room-wide is forgotten
  for (const key of ['child_lock', 'humidity_alarm_threshold', 'nox_boost_threshold', 'ignore_window_guard', 'peer_check']) assert.ok(key in file.settings, key);
  for (const key of Object.keys(file.settings)) assert.doesNotMatch(key, /^config_|name|fan_type|outdoor|key|bt_proxy|modus/);
  await page.locator('#tr_copy').click();
  await toast(/Text kopiert|Kopieren nicht möglich/);
  await page.keyboard.press('Escape');
  assert.ok(!await visible('tr'));
  assert.deepEqual(device.sets, []);
});

test('transfer: check, choose, apply, undo', async () => {
  delete device.state.nox_boost_threshold;
  await open({device_name: 'Kinderzimmer', child_lock: true, auto_co2_threshold: 1000, night_start: '22:00', night_enabled: false});
  await trOpenFile(trFile({auto_co2_threshold: 900, child_lock: false, night_enabled: true, night_start: '21:30', night_end: device.state.night_end,
                           vacation_mode: 'Gibt es nicht', nox_boost_threshold: 30, automatik_max_luefterstufe: 99, luefter_modus: 'Aus', config_device_id: 9}));
  await eventually(() => trText('title'), 'Änderungen prüfen');
  const body = await trText('body');
  assert.match(body, /CO2-Grenzwert RAUMWEIT\s+1000 ppm → 900 ppm/);
  assert.match(body, /NUR DIESES GERÄT\s+an → aus/);
  assert.match(body, /beide Geräte dieses Raums/);
  assert.match(body, /1 Einstellung ist schon gleich\. Übersprungen[^]*Max\. Stufe[^]*Schwelle[^]*Urlaubsmodus/);
  assert.doesNotMatch(body, /Geräte-ID|Lüfter Modus/);
  assert.equal(await trText('go'), '4 Einstellungen übernehmen');
  assert.deepEqual(device.sets, []);  // nothing happens before the confirmation
  await page.locator('[data-tr=child_lock]').uncheck();
  assert.equal(await trText('go'), '3 Einstellungen übernehmen');
  await page.locator('#tr_go').click();
  await eventually(() => trText('title'), 'Einstellungen übernommen');
  assert.match(await trText('body'), /3 von 3 Einstellungen auf Kinderzimmer/);
  assert.deepEqual(device.sets, [['auto_co2_threshold', '900'], ['night_enabled', '1'], ['night_start', '21:30']]);
  await page.locator('#tr_undo').click();
  await toast('Vorherige Werte wiederhergestellt');
  assert.deepEqual(device.sets.slice(3), [['auto_co2_threshold', '1000'], ['night_enabled', '0'], ['night_start', '22:00']]);
  assert.ok(!await visible('tr'));
});

test('transfer: wrong files, pasted text, nothing to change', async () => {
  await open({device_name: ''});
  for (const wrong of ['kein JSON', 'null', '{"a": 1}', {ventosync: 'settings', format: 1}]) {
    await trOpenFile(wrong);
    await toast('Das sind keine VentoSync-Einstellungen');
    await page.evaluate(() => { document.getElementById('toasts').innerHTML = ''; });
    await page.locator('#tr_cancel').click();
  }
  await trOpenFile(trFile({}, {format: 2}));
  await toast('neueren Firmware');
  await page.locator('#tr_text').fill(JSON.stringify(trFile({auto_co2_threshold: device.state.auto_co2_threshold}, {name: '<img src=x onerror=alert(1)>'})));
  await page.locator('#tr_next').click();
  await eventually(() => trText('title'), 'Nichts zu ändern');
  assert.match(await trText('body'), /<img src=x/);  // shown as text
  await page.locator('#tr_done').click();
  assert.deepEqual(device.sets, []);
});

test('transfer: busy device and values it does not take', async () => {
  await open({auto_co2_threshold: 1000, night_level: 3});
  await trOpenFile(trFile({auto_co2_threshold: 900, night_level: 2}));
  device.setStatus = 503;  // queue full: asked again
  await page.locator('#tr_go').click();
  await eventually(async () => device.requests.filter(r => r === '/set').length > 1, true);
  await page.keyboard.press('Escape');
  assert.ok(await visible('tr'));  // stays open while it writes
  device.setStatus = 200;
  await eventually(() => trText('title'), 'Einstellungen übernommen');
  assert.equal(device.sets.length, 2);
  device.ignoreSets = true;
  await page.locator('#tr_undo').click();
  await page.locator('#toasts').getByText('Nicht zurückgesetzt').waitFor({timeout: 9000});
  await page.locator('#tr_done').click();
  await trOpenFile(trFile({auto_co2_threshold: 1100}));
  await page.locator('#tr_go').click();
  await page.locator('#tr_title').getByText('Nicht alles übernommen').waitFor({timeout: 9000});
  assert.match(await trText('body'), /0 von 1 Einstellung[^]*Nicht übernommen: CO2-Grenzwert/);
});

test('transfer: from the setup wizard, on a small phone', async () => {
  await page.setViewportSize({width: 340, height: 700});
  await openNew({auto_co2_threshold: 1000});
  await page.evaluate(() => wizGo(3));
  await page.locator('#wiz_import').click();
  await page.locator('#tr_file').setInputFiles({name: 'x.json', mimeType: 'application/json',
    buffer: Buffer.from(JSON.stringify(trFile({auto_co2_threshold: 850, co2_boost_start: 1900, vacation_mode: 'Wärmerückgewinnung'})))});
  await eventually(() => trText('title'), 'Änderungen prüfen');
  assert.ok(await page.evaluate(() => { const el = document.getElementById('tr'); return el.scrollWidth <= el.clientWidth; }));
  await page.locator('#tr_go').click();
  await eventually(() => trText('title'), 'Einstellungen übernommen');
  await page.keyboard.press('Escape');  // closes the transfer, not the wizard
  assert.ok(!await visible('tr'));
  assert.ok(await visible('wiz'));
  assert.equal(await page.locator('#wiz_auto_co2_threshold').inputValue(), '850');
});

// --- Transfer between the devices of the house -------------------------------------

let others = [];
/// Three more devices: one in the room of `device`, two in another room (they share their room-wide settings).
async function openHouse(state = {}) {
  others = [];
  for (const [host, name, floor, room, id] of [['ventosync-00000a', 'Küche', 1, 2, 1], ['ventosync-00000b', '<b>Diele</b>', 1, 2, 2], ['ventosync-00000c', '', 1, 1, 2]]) {
    const d = new FakeDevice();
    Object.assign(d.state, {device_name: name, config_floor_id: floor, config_room_id: room, config_device_id: id});
    Object.assign(d, {host, ip: '192.168.1.1' + others.length});
    await d.start();
    others.push(d);
  }
  const [a, b] = others;
  for (const [from, to] of [[a, b], [b, a]]) from.onSet = k => { if (from.meta.room_wide.includes(k)) to.update({[k]: from.state[k]}); };
  device.house = [...others].reverse();
  await open({device_name: 'Schlafzimmer', config_floor_id: 1, config_room_id: 1, config_device_id: 1, auto_co2_threshold: 900, child_lock: true, ...state});
}
const stopOthers = () => others.splice(0).forEach(d => d.stop());
const trTitle = expected => page.locator(`#tr_title:text-is("${expected}")`).waitFor({timeout: 15000});

test('house: take over the settings of a device in another room', async t => {
  t.after(stopOthers);
  device.searches = 1;
  await openHouse();
  others[0].busy = 2;
  Object.assign(others[0].state, {auto_co2_threshold: 1200, child_lock: false, luefter_modus: 'Aus'});
  await page.locator('#btn_hs').click();
  await eventually(() => text('hs_search'), 'Suche VentoSync-Geräte im WLAN …');
  await page.locator('#hs_from').waitFor();
  assert.match(await trText('body'), /3 Geräte in 2 Räumen/);
  await page.locator('#hs_from').click();
  const body = await trText('body');
  assert.match(body, /Stockwerk 1 · Raum 1[^]*Schlafzimmer[^]*dieses Gerät[^]*Gerät 2[^]*Stockwerk 1 · Raum 2[^]*Küche[^]*Master[^]*<b>Diele<\/b>/);
  assert.ok(await page.locator('#tr_go').isDisabled());
  await page.locator('[name=hs_src]').nth(2).check();
  await page.locator('#tr_go').click();
  await trTitle('Änderungen prüfen');
  assert.match(await trText('body'), /Vorlage Küche → Schlafzimmer[^]*900 ppm → 1200 ppm/);
  await page.locator('#tr_back').click();
  await trTitle('Von welchem Gerät?');
  await page.locator('[name=hs_src]').nth(2).check();
  await page.locator('#tr_go').click();
  await trTitle('Änderungen prüfen');
  await page.locator('#tr_go').click();
  await trTitle('Einstellungen übernommen');
  assert.deepEqual(device.sets, [['auto_co2_threshold', '1200'], ['child_lock', '0']]);
  assert.deepEqual(others.flatMap(d => d.sets), []);
});

test('house: transfer to a whole room with progress, undo', async t => {
  t.after(stopOthers);
  await openHouse();
  const [a, b, mate] = others;
  Object.assign(a.state, {auto_co2_threshold: 1000, child_lock: false});
  Object.assign(b.state, {auto_co2_threshold: 1000, child_lock: false});
  delete b.state.nox_boost_threshold;  // without an SGP41 board
  const before = [{...a.state}, {...b.state}];
  await page.locator('#btn_hs').click();
  await page.locator('#hs_to').click();
  assert.ok(await page.locator('#tr_go').isDisabled());
  assert.ok(await page.locator('[data-hs]').first().isDisabled());  // this device
  assert.equal(await page.locator('[data-hs-room]').count(), 1);
  await page.locator('[data-hs-room="1/2"]').check();
  assert.equal(await trText('go'), 'Auf 2 Geräte übertragen');
  await page.locator('[data-hs="192.168.1.11"]').uncheck();
  assert.ok(!await page.locator('[data-hs-room]').isChecked());
  assert.equal(await trText('go'), 'Auf 1 Gerät übertragen');
  await page.locator('[data-hs="192.168.1.11"]').check();
  assert.ok(await page.locator('[data-hs-room]').isChecked());
  a.busy = 1;
  await page.evaluate(() => {
    window.SEEN = new Set();
    new MutationObserver(() => SEEN.add(document.getElementById('tr_body').innerText)).observe(document.getElementById('tr_body'), {childList: true});
  });
  await page.locator('#tr_go').click();
  await trTitle('Einstellungen werden übertragen');
  await page.keyboard.press('Escape');
  assert.ok(await visible('tr'));  // stays open while it writes
  await trTitle('Alles übertragen');
  const seen = await page.evaluate(() => [...SEEN].join('|'));
  for (const step of [/wartet/, /liest/, /1 von 2/, /wird geprüft/, /0 von 2 fertig/, /1 von 2 fertig/, /2 von 2 fertig/]) assert.match(seen, step);
  assert.match(await trText('body'), /Küche\s+2 Einstellungen gespeichert und geprüft[^]*<b>Diele<\/b>\s+1 Einstellung gespeichert und geprüft, 1 nicht vorhanden/);
  assert.deepEqual(a.sets, [['auto_co2_threshold', '900'], ['child_lock', '1']]);
  assert.deepEqual(b.sets, [['child_lock', '1']]);  // the room-wide value came from its room
  assert.deepEqual([mate.sets, device.sets], [[], []]);
  await page.locator('#tr_undo').click();
  await trTitle('Vorherige Werte wiederhergestellt');
  assert.deepEqual([a.state, b.state], before);
  await page.locator('#tr_done').click();
  assert.ok(!await visible('tr'));
});

test('house: a device that is off, one that refuses a value, repeat', async t => {
  t.after(stopOthers);
  await openHouse({auto_co2_threshold: 950});
  const [a, b, mate] = others;
  await page.locator('#btn_hs').click();
  await page.locator('#hs_to').click();
  for (const el of await page.locator('[data-hs]:enabled').all()) await el.check();
  a.goOffline();
  Object.assign(mate.state, {child_lock: false, auto_co2_threshold: 950});
  mate.ignoreSets = true;
  await page.locator('#tr_go').click();
  await trTitle('Nicht alles übertragen');
  const body = await trText('body');
  assert.match(body, /1 von 3 fertig/);
  assert.match(body, /Küche\s+nicht erreichbar/);
  assert.match(body, /Gerät 2\s+nicht übernommen: Kindersicherung/);
  const sent = b.sets.length;
  a.online = true;
  mate.ignoreSets = false;
  await page.locator('#tr_retry').click();
  await trTitle('Alles übertragen');
  assert.match(await trText('body'), /3 von 3 fertig/);
  assert.equal(b.sets.length, sent);  // finished devices are left alone
  assert.ok(mate.state.child_lock && a.state.auto_co2_threshold === 950);
});

test('house: nobody there, silent devices, search fails', async t => {
  t.after(stopOthers);
  await openHouse();
  others[0].goOffline();
  others[1].status = 401;  // own build with a web login
  device.house = others.slice(0, 2);
  await page.locator('#btn_hs').click();
  await page.locator('#tr_body').getByText('Kein anderes VentoSync-Gerät gefunden').waitFor();
  assert.match(await trText('body'), /antwortet aber nicht: ventosync-00000a, ventosync-00000b[^]*Weg über die Datei/);
  device.house = [others[2]];
  await page.locator('#tr_again').click();
  await page.locator('#hs_from').click();
  await page.locator('[name=hs_src]:enabled').check();
  others[2].goOffline();
  await page.locator('#tr_go').click();
  await toast('Gerät 2: nicht erreichbar');
  assert.ok(await page.locator('#tr_go').isEnabled());
  await page.locator('#tr_back').click();
  await page.locator('#tr_done').click();
  await page.route('**/house', route => route.abort());
  await page.locator('#btn_hs').click();
  await toast('Die Suche ist fehlgeschlagen');
});

test('house: closing the dialog ends the search', async t => {
  t.after(stopOthers);
  await openHouse();
  device.searches = 1;
  await page.locator('#btn_hs').click();
  await page.locator('#tr_cancel').click();
  await page.waitForTimeout(900);
  assert.ok(!await visible('tr'));
});

test('house: from the setup wizard, on a small phone', async t => {
  t.after(stopOthers);
  await page.setViewportSize({width: 340, height: 700});
  device.state = fixture('state_new');
  await openHouse({device_name: '', auto_co2_threshold: 1000});
  others[0].state.auto_co2_threshold = 850;
  await page.evaluate(() => wizGo(3));
  await page.locator('#wiz_house').click();
  await trTitle('Von welchem Gerät?');
  const fits = () => page.evaluate(() => { const el = document.getElementById('tr'); return el.scrollWidth <= el.clientWidth; });
  assert.ok(await fits());
  await page.locator('[name=hs_src]:enabled').nth(1).check();
  await page.locator('#tr_go').click();
  await trTitle('Änderungen prüfen');
  await page.locator('#tr_go').click();
  await trTitle('Einstellungen übernommen');
  await page.keyboard.press('Escape');
  assert.ok(await visible('wiz'));
  assert.equal(await page.locator('#wiz_auto_co2_threshold').inputValue(), '850');
  await page.evaluate(() => { hsOpen(); });  // the other direction fits as well
  await page.locator('#hs_to').click();
  assert.ok(await fits());
});
