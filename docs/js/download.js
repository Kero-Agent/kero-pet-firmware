// Binary data from the robot: a microphone recording ("mic rec") or a camera
// picture ("cam snap"). The firmware sends it as text (shell_send_data() in
// components/shell/shell.c):
//   DATA <bytes> <info>
//   <base64, 76 characters per line> ...
//   END

import { cleanText } from './link.js';

const atPrompt = (tail) => /(^|\n)kero>[ \t]*$/.test(tail);

/** The DATA ... END block inside a command's output, or null. */
export function parseData(text) {
  const head = /DATA (\d+) ?([^\r\n]*)\r?\n/.exec(text);
  if (!head) return null;
  const start = head.index + head[0].length;
  const end = text.indexOf('END', start);
  if (end < 0) return null;
  const bin = atob(text.slice(start, end).replace(/[^A-Za-z0-9+/=]/g, ''));
  const bytes = new Uint8Array(bin.length);
  for (let i = 0; i < bin.length; i++) bytes[i] = bin.charCodeAt(i);
  if (bytes.length !== Number(head[1])) {
    throw new Error('数据不完整：应该有 ' + head[1] + ' 字节，收到 ' + bytes.length + ' 字节');
  }
  return { info: head[2].trim().split(/\s+/), bytes };
}

/**
 * Run a command that answers with a DATA block. `io` comes from Link.exclusive().
 * Rejects with a readable message when the robot answers with an error instead.
 */
export async function downloadData(io, cmd, ms = 15000) {
  io.clear();
  await io.write(cmd + '\n');
  // Only the end of the text is looked at: the block can be a few hundred kilobytes.
  const tail = () => cleanText(io.text().slice(-400));
  await io.waitFor(() => /\nEND\s/.test(tail()) || atPrompt(tail()), ms, '等待数据');
  const text = io.text();
  await io.waitFor(() => atPrompt(tail()), 2000, '等待提示符').catch(() => {});
  const data = parseData(text);
  if (data) return data;
  const clean = cleanText(text);
  if (/Unrecognized/.test(clean) || /^usage:/m.test(clean)) throw new Error('这个固件还不支持这个功能，先在左边"固件更新"里烧录最新固件');
  if (/not initialised/.test(clean)) throw new Error('这个模块没有启动成功（看左边的模块状态）');
  const err = /ERR ([^\n]*)/.exec(clean);
  throw new Error(err ? err[1].trim() : '机器人没有发回数据');
}

/** 16-bit little-endian bytes to samples. */
export function pcmSamples(bytes) {
  const out = new Int16Array(bytes.length >> 1);
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  for (let i = 0; i < out.length; i++) out[i] = view.getInt16(i * 2, true);
  return out;
}

/** How loud a recording is, with the constant offset taken out first. Levels are 0..1 of full scale. */
export function soundLevel(samples) {
  let sum = 0;
  for (const v of samples) sum += v;
  const dc = samples.length ? sum / samples.length : 0;
  let peak = 0, sq = 0;
  for (const v of samples) {
    const a = Math.abs(v - dc);
    if (a > peak) peak = a;
    sq += (v - dc) * (v - dc);
  }
  const rms = samples.length ? Math.sqrt(sq / samples.length) : 0;
  return { dc, peak: peak / 32768, rms: rms / 32768 };
}

/**
 * A mono 16-bit WAV file. `gain` multiplies the samples (offset removed first,
 * clipped at full scale): microphone recordings are quiet.
 */
export function wavFile(samples, rate, gain = 1) {
  const { dc } = soundLevel(samples);
  const out = new DataView(new ArrayBuffer(44 + samples.length * 2));
  const text = (at, s) => { for (let i = 0; i < s.length; i++) out.setUint8(at + i, s.charCodeAt(i)); };
  text(0, 'RIFF'); out.setUint32(4, 36 + samples.length * 2, true); text(8, 'WAVEfmt ');
  out.setUint32(16, 16, true); out.setUint16(20, 1, true); out.setUint16(22, 1, true);
  out.setUint32(24, rate, true); out.setUint32(28, rate * 2, true); out.setUint16(32, 2, true); out.setUint16(34, 16, true);
  text(36, 'data'); out.setUint32(40, samples.length * 2, true);
  for (let i = 0; i < samples.length; i++) {
    const v = Math.round((samples[i] - dc) * gain);
    out.setInt16(44 + i * 2, Math.max(-32768, Math.min(32767, v)), true);
  }
  return new Uint8Array(out.buffer);
}

/** Camera pixels (RGB565, high byte first) to canvas pixels (RGBA). */
export function rgb565ToRgba(bytes, width, height) {
  const out = new Uint8ClampedArray(width * height * 4);
  for (let i = 0; i < width * height; i++) {
    const v = (bytes[2 * i] << 8) | bytes[2 * i + 1];
    const r = v >> 11, g = (v >> 5) & 0x3F, b = v & 0x1F;
    out[4 * i] = (r << 3) | (r >> 2);
    out[4 * i + 1] = (g << 2) | (g >> 4);
    out[4 * i + 2] = (b << 3) | (b >> 2);
    out[4 * i + 3] = 255;
  }
  return out;
}
