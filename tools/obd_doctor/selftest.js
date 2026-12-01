// 解析逻辑自测：不连 BLE，直接拿"真机上会收到的 ELM327 文本响应"验证
// 跑法: node tools/obd_doctor/selftest.js
'use strict';

// ---- 从 index.html 里原样复制的纯函数（保持一致，改了两边都要改）----
function extractPidData(resp, pidHex) {
  if (!resp) return null;
  const lines = resp.split(/[\r\n]+/);
  for (const line of lines) {
    const txt = line.replace(/\s+/g, ' ').trim().toUpperCase();
    if (!txt) continue;
    const re = new RegExp('(?:^|\\s)41\\s*' + pidHex + '\\s*([0-9A-F]{2}(?:\\s+[0-9A-F]{2})*)');
    const m = re.exec(txt);
    if (!m) continue;
    let bytes = m[1].trim().split(/\s+/).map(h => parseInt(h, 16)).filter(n => !isNaN(n));
    if (bytes.length > 8) bytes = bytes.slice(0, 8);
    return bytes.length ? bytes : null;
  }
  return null;
}
function hasNoData(resp) { return !resp || /NO\s*DATA/i.test(resp); }

// ---- 测试用例 ----
const cases = [
  // [描述, 响应文本, pid, 期望]
  ['CAN 带头 + RPM 3360',      '7E8 06 41 0C 1A F8 \r\r>',   '0C', [0x1A, 0xF8]],
  ['CAN 无头 + 水温 83C',      '41 05 7B \r\r>',             '05', [0x7B]],
  ['多帧/多行响应取第一帧',     '7E8 04 41 05 7B \r7E9 04 41 05 7B \r\r>', '05', [0x7B]],
  ['NO DATA',                 'NO DATA\r\r>',               '0C', null],
  ['SEARCHING 后无数据',        'SEARCHING...\rNO DATA\r\r>', '0C', null],
  ['回显未关闭（含命令回显）',   '010C\r41 0C 1A F8 \r\r>',    '0C', [0x1A, 0xF8]],
  ['响应中有 ?',               '?\r\r>',                     '0C', null],
  ['水位符缺失（截断）',         '41 0C',                     '0C', null],
  ['PID 位图 0100',            '7E8 06 41 00 BE 3F A8 13 \r\r>', '00', [0xBE,0x3F,0xA8,0x13]],
];

let pass = 0, fail = 0;
for (const [name, resp, pid, expect] of cases) {
  const got = extractPidData(resp, pid);
  const ok = JSON.stringify(got) === JSON.stringify(expect);
  console.log(`${ok ? '✓' : '✗'} ${name}`);
  if (!ok) { console.log(`   期望 ${JSON.stringify(expect)} 实得 ${JSON.stringify(got)}`); fail++; }
  else pass++;
}

// ---- 电压 / 协议 解析 ----
function parseVolt(r) {
  if (!r) return null;
  const m = r.match(/(\d{1,2}\.\d)\s*V/i);
  return m ? parseFloat(m[1]) : null;
}
const voltCases = [
  ['12.6V 正常', '12.6V\r\r>', 12.6],
  ['11.2V 偏低', '11.2V\r\r>', 11.2],
  ['0.0V 未上电', '0.0V\r\r>', 0.0],
  ['读不到',      '?\r\r>',     null],
];
for (const [name, resp, expect] of voltCases) {
  const got = parseVolt(resp);
  const ok = got === expect;
  console.log(`${ok ? '✓' : '✗'} 电压解析: ${name}`);
  if (!ok) { console.log(`   期望 ${expect} 实得 ${got}`); fail++; } else pass++;
}

function parseProto(dpn) {
  if (!dpn) return '';
  const m = dpn.replace(/[\r\n>]/g, ' ').match(/\b([0-9A-F])\s*([0-9A-F]{0,2})\b/i);
  return m ? (m[1] + (m[2] || '')) : '';
}
const protoCases = [
  ['A6 = 自动后锁定 CAN 11/500', 'A6\r\r>', 'A6'],
  ['6 = 固定 CAN',              '6\r\r>',  '6'],
];
for (const [name, resp, expect] of protoCases) {
  const got = parseProto(resp);
  const ok = got === expect;
  console.log(`${ok ? '✓' : '✗'} 协议解析: ${name}`);
  if (!ok) { console.log(`   期望 ${JSON.stringify(expect)} 实得 ${JSON.stringify(got)}`); fail++; } else pass++;
}

console.log(`\n通过 ${pass} / 失败 ${fail}`);
process.exit(fail ? 1 : 0);
