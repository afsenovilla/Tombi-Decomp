// The relay of the port's link option (port2/runtime/link.c): rooms of up to four games that share one GAME block.
// One Durable Object holds every room, so the free plan's daily duration covers it all day.
//
// client -> relay   01 poses           passed on to the others of the room
//                   02 changes         n x (u16 offset, u8 kind, value): 1 OR u8, 2 MAX u8, 3 ADD s8, 4 SET u8, 5 ADD s32
//                   03 block           the whole block, taken only while the room has none
// relay -> client   80 refusal (text)  81 slot, has block        82 n x (u8 slot, u8 here, u8 length, name)
//                   83 slot, poses     84 the block              85 slot, n x (u16 offset, u8 width, the value now)
import { DurableObject } from "cloudflare:workers";

const PROTOCOL = 1, SIZE = 0x988, SLOTS = 4, IDLE_MS = 90 * 86400e3, FLUSH_MS = 3000, RATE = 80;
const text = new TextEncoder();
const frame = (type, ...parts) => {
  const out = new Uint8Array(1 + parts.reduce((n, p) => n + p.length, 0));
  let at = 1;
  out[0] = type;
  for (const p of parts) { out.set(p, at); at += p.length; }
  return out;
};

// one room's block after a list of changes; returns the values to announce, null for a malformed list
export function apply(block, msg) {
  const view = new DataView(block.buffer, block.byteOffset), out = [];
  const src = new DataView(msg.buffer, msg.byteOffset);
  for (let i = 0; i < msg.length;) {
    if (i + 4 > msg.length) return null;
    const off = src.getUint16(i, true), kind = msg[i + 2], wide = kind === 5;
    if (kind < 1 || kind > 5 || off + (wide ? 4 : 1) > SIZE || i + (wide ? 7 : 4) > msg.length) return null;
    const v = msg[i + 3];
    if (kind === 1) block[off] |= v;
    else if (kind === 2) block[off] = Math.max(block[off], v);
    else if (kind === 3) block[off] = Math.min(255, Math.max(0, block[off] + src.getInt8(i + 3)));
    else if (kind === 4) block[off] = v;
    else view.setUint32(off, Math.min(0xffffffff, Math.max(0, view.getUint32(off, true) + src.getInt32(i + 3, true))), true);
    out.push(off & 255, off >> 8, wide ? 4 : 1, ...block.subarray(off, off + (wide ? 4 : 1)));
    i += wide ? 7 : 4;
  }
  return new Uint8Array(out);
}

export class Hub extends DurableObject {
  constructor(ctx, env) {
    super(ctx, env);
    this.rooms = new Map();   // code -> {block, players: [{id, name}], seen, dirty}
    this.rate = new WeakMap();
  }

  async room(code) {
    let r = this.rooms.get(code);
    if (!r) {
      const kept = await this.ctx.storage.get("room:" + code);
      r = this.rooms.get(code);          // (another request may have read it meanwhile)
      if (!r) this.rooms.set(code, r = kept || { block: null, players: [], seen: Date.now() });
    }
    return r;
  }

  sockets(code) { return this.ctx.getWebSockets(code); }

  send(ws, data) { try { ws.send(data); } catch { /* closing */ } }

  async touch(r) {
    r.seen = Date.now();
    r.dirty = true;
    const at = await this.ctx.storage.getAlarm();
    if (at === null || at > Date.now() + FLUSH_MS) await this.ctx.storage.setAlarm(Date.now() + FLUSH_MS);
  }

  async alarm() {
    for (const [code, r] of this.rooms) {
      if (r.dirty) {
        r.dirty = false;
        await this.ctx.storage.put("room:" + code, { block: r.block, players: r.players, seen: r.seen });
      } else if (!this.sockets(code).length) this.rooms.delete(code);
    }
    const last = (await this.ctx.storage.get("swept")) || 0;
    if (Date.now() - last > 86400e3) {
      await this.ctx.storage.put("swept", Date.now());
      for (const [key, r] of await this.ctx.storage.list({ prefix: "room:" }))
        if (Date.now() - r.seen > IDLE_MS && !this.sockets(key.slice(5)).length) await this.ctx.storage.delete(key);
    }
    if (await this.ctx.storage.getAlarm() === null) await this.ctx.storage.setAlarm(Date.now() + 86400e3);
  }

  roster(code, r) {
    const here = new Set(this.sockets(code).map((s) => s.deserializeAttachment()).filter((a) => a && !a.gone).map((a) => a.slot));
    const parts = [];
    r.players.forEach((p, slot) => {
      if (!p) return;
      const name = text.encode(p.name);
      parts.push(Uint8Array.of(slot, here.has(slot) ? 1 : 0, name.length), name);
    });
    const msg = frame(0x82, Uint8Array.of(r.players.filter(Boolean).length), ...parts);
    for (const s of this.sockets(code)) this.send(s, msg);
  }

  async fetch(request) {
    const url = new URL(request.url), code = url.pathname.slice(3), q = url.searchParams;
    const [client, ws] = Object.values(new WebSocketPair());
    const refuse = (why) => {
      ws.accept();
      ws.send(frame(0x80, text.encode(why)));
      ws.close(4000, why);
      return new Response(null, { status: 101, webSocket: client });
    };
    if (+q.get("v") !== PROTOCOL) return refuse("version");
    const id = (q.get("id") || "").slice(0, 40), name = [...(q.get("name") || "")].slice(0, 16).join("") || "Tombi";
    if (!id) return refuse("version");
    const r = await this.room(code);
    if (q.get("join") === "1" && !r.players.some(Boolean)) { this.rooms.delete(code); return refuse("noroom"); }
    const here = new Map();
    for (const s of this.sockets(code)) { const a = s.deserializeAttachment(); if (a && !a.gone) here.set(a.slot, s); }
    // the player's own slot (the hair colour) again, else a free one, else one of a player who is not here
    let slot = r.players.findIndex((p) => p && p.id === id);
    if (slot < 0) for (let i = 0; i < SLOTS && slot < 0; i++) if (!r.players[i]) slot = i;
    if (slot < 0) for (let i = SLOTS - 1; i > 0 && slot < 0; i--) if (!here.has(i)) slot = i;
    if (slot < 0) return refuse("full");
    const old = here.get(slot);
    if (old) {               // the same player again: a dropped connection not noticed yet
      old.serializeAttachment({ code, slot, gone: true });
      try { old.close(4001, "again"); } catch { /* closed */ }
    }
    r.players[slot] = { id, name };
    this.ctx.acceptWebSocket(ws, [code]);
    ws.serializeAttachment({ code, slot });
    this.send(ws, frame(0x81, Uint8Array.of(slot, r.block ? 1 : 0)));
    if (r.block) this.send(ws, frame(0x84, r.block));
    this.roster(code, r);
    await this.touch(r);
    return new Response(null, { status: 101, webSocket: client });
  }

  async webSocketMessage(ws, data) {
    const at = ws.deserializeAttachment();
    if (!at || at.gone || typeof data === "string") return;
    const msg = new Uint8Array(data), now = Date.now();
    let c = this.rate.get(ws);
    if (!c || now - c.t > 1000) this.rate.set(ws, c = { t: now, n: 0 });
    if (++c.n > RATE || !msg.length || msg.length > 4200) { ws.close(4002, "rate"); return; }
    const others = () => this.sockets(at.code).filter((s) => s !== ws);
    if (msg[0] === 1 && msg.length <= 128) {
      const out = frame(0x83, Uint8Array.of(at.slot), msg.subarray(1));
      for (const s of others()) this.send(s, out);
      return;
    }
    const r = await this.room(at.code);
    if (msg[0] === 3 && msg.length === SIZE + 1) {
      if (!r.block) {
        r.block = msg.slice(1);
        for (const s of others()) this.send(s, frame(0x84, r.block));
        await this.touch(r);
      } else this.send(ws, frame(0x84, r.block));      // (somebody was first)
    } else if (msg[0] === 2 && r.block) {
      const values = apply(r.block, msg.subarray(1));
      if (!values) return;
      const out = frame(0x85, Uint8Array.of(at.slot), values);
      for (const s of this.sockets(at.code)) this.send(s, out);
      await this.touch(r);
    }
  }

  async webSocketClose(ws) {
    const at = ws.deserializeAttachment();
    if (!at || at.gone) return;
    ws.serializeAttachment({ ...at, gone: true });
    try { ws.close(); } catch { /* closed */ }
    const r = await this.room(at.code);
    this.roster(at.code, r);
    await this.touch(r);
  }

  webSocketError(ws) { return this.webSocketClose(ws); }
}

export default {
  fetch(request, env) {
    const { pathname } = new URL(request.url);
    if (!/^\/r\/[A-Z2-9]{6}$/.test(pathname)) return new Response("ok\n");
    if (request.headers.get("Upgrade") !== "websocket") return new Response("websocket only\n", { status: 426 });
    return env.HUB.get(env.HUB.idFromName("hub"), { locationHint: "weur" }).fetch(request);
  },
};
