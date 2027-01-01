// VentoSync HRV – https://github.com/thomasengeroff-dotcom/VentoSync
// Copyright (c) 2026 Thomas Engeroff
// SPDX-License-Identifier: GPL-3.0-or-later
//
// File:        fake_device.mjs
// Description: A device for the page tests: serves dashboard.html and answers like components/wrg_dashboard.
// Created:     2026-12-26
// Modified:    2027-01-01

import fs from 'node:fs';
import http from 'node:http';
import path from 'node:path';

const COMPONENT = path.join(import.meta.dirname, '../../components/wrg_dashboard');
// Real answers of the firmware code, written by the simulation (test web_fixtures_for_the_page)
const FIXTURES = path.join(process.env.VENTOSYNC_SIM_OUT || '/tmp/ventosync_device_sim', 'fixtures');
export const fixture = name => JSON.parse(fs.readFileSync(path.join(FIXTURES, name + '.json'), 'utf8'));

/// The page as components/wrg_dashboard/__init__.py builds it (stylesheet inlined).
export const PAGE = fs.readFileSync(path.join(COMPONENT, 'dashboard.html'), 'utf8')
  .replace('<link rel="stylesheet" href="dashboard.css">',
           () => `<style>${fs.readFileSync(path.join(COMPONENT, 'dashboard.css'), 'utf8')}</style>`);

export class FakeDevice {
  state = fixture('state');
  meta = fixture('meta');
  history = fixture('history');
  log = fixture('log');
  streaming = true;     // false: /stream answers 503, the page has to poll
  online = true;        // false: connections are cut
  stall = '';           // path whose answer stops after the headers (connection lost)
  setStatus = 200;      // answer to /set
  ignoreSets = false;   // accepted, but the value stays (e.g. overruled by the Master)
  sets = [];            // [key, value] of every accepted /set
  requests = [];        // paths
  onSet = () => {};
  house = [];           // other FakeDevices that the search finds; `host` and `version` as announced
  searches = 0;         // GET /house answers that still say "searching"
  busy = 0;             // answers 503 to this many requests of other devices
  #clients = new Set();

  async start() {
    this.server = http.createServer((req, res) => this.#handle(req, res));
    await new Promise(done => this.server.listen(0, '127.0.0.1', done));
    this.url = `http://127.0.0.1:${this.server.address().port}/`;
  }
  stop() {
    this.server.closeAllConnections();
    this.server.close();
  }
  /// Changes values and tells all stream clients.
  update(values) {
    Object.assign(this.state, values);
    for (const res of this.#clients) this.#push(res);
  }
  goOffline() {
    this.online = false;
    this.server.closeAllConnections();
  }
  #push(res) {
    res.write(`event: state\ndata: ${JSON.stringify(this.state)}\n\n`);
  }
  /// Passes the request on like the firmware (handle_peer_), here to an object instead of an address.
  #peer(req, send) {
    const query = new URL(req.url, this.url).searchParams, other = this.house.find(d => d.ip === query.get('ip'));
    let body = '';
    req.on('data', chunk => { body += chunk; }).on('end', async () => {
      if (!other) return send(404, 'text/plain', '');
      if (!other.online) return send(504, 'text/plain', 'No answer');
      if (other.status) return send(other.status, 'text/plain', '');
      if (other.busy-- > 0) return send(503, 'text/plain', 'Busy');
      const write = req.method === 'POST';
      if (write && req.headers['x-ventosync'] === undefined) return send(403, 'text/plain', '');
      const answer = await fetch(other.url + (write ? 'set' : query.get('path')),
        write ? {method: 'POST', headers: {'X-VentoSync': '1', 'Content-Type': 'application/x-www-form-urlencoded'}, body} : {});
      send(answer.status, 'application/json', await answer.text());
    });
  }
  #handle(req, res) {
    this.requests.push(req.url);
    if (!this.online) return req.socket.destroy();
    const send = (status, type, body) => res.writeHead(status, {'Content-Type': type}).end(body);
    const json = body => send(200, 'application/json', JSON.stringify(body));
    if (req.url === this.stall) return res.writeHead(200, {'Content-Type': 'application/json'}).write('{');
    if (req.url === '/') return send(200, 'text/html', PAGE);
    if (req.url === '/state') return json(this.state);
    if (req.url === '/meta') return this.meta ? json(this.meta) : send(503, 'text/plain', 'Not ready');
    if (req.url === '/house') {
      const devices = this.house.map(d => ({host: d.host, ip: d.ip, version: '1.11.0'}));
      return json(this.searches-- > 0 ? {searching: true, devices: []} : {searching: false, devices});
    }
    if (req.url.startsWith('/peer?')) return this.#peer(req, send);
    if (req.url === '/history') return json(this.history);
    if (req.url === '/log') return json(this.log);
    if (req.url === '/stream') {
      if (!this.streaming) return send(503, 'text/plain', 'Too many streams');
      res.writeHead(200, {'Content-Type': 'text/event-stream'});
      this.#clients.add(res);
      res.on('close', () => this.#clients.delete(res));
      return this.#push(res);
    }
    if (req.url !== '/set') return send(404, 'text/plain', '');
    let body = '';
    req.on('data', chunk => { body += chunk; }).on('end', () => {
      if (req.method !== 'POST' || req.headers['x-ventosync'] === undefined) return send(403, 'text/plain', '');
      if (this.setStatus !== 200) return send(this.setStatus, 'text/plain', '');
      const form = new URLSearchParams(body), key = form.get('id'), text = form.get('val');
      this.sets.push([key, text]);
      send(200, 'text/plain', 'OK');
      if (this.ignoreSets || !(key in this.state)) return this.onSet(key, text);
      const old = this.state[key];
      this.update({[key]: typeof old === 'boolean' ? Number(text) > 0.5 : typeof old === 'number' ? Number(text) : text});
      this.onSet(key, text);
    });
  }
}
