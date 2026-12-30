#!/usr/bin/env python3
"""로봇 화면용 확장(ZETIN 로봇 화면) 만들기 + 보드 값을 읽는 코드(reader_js).

mBlock 기본 "업로드 모드 방송" 확장은 예제를 바꿔 열면 값 전달이 끊기고 옛날 값만 남을 때가 있다.
그래서 신청·취소가 필요한 전달 통로를 쓰지 않는다.
  - 보드 쪽 (ZETIN 2회차 선): onRead에서 받은 바이트를 직접 풀어 window.__zetinScreen에 적는다.
  - 무대 쪽 (ZETIN 로봇 화면): '로봇 값 [이름]' 블록이 그 자리를 바로 읽는다.
무대 그림들은 '로봇 화면' 신호로 시작한다. 값이 오는데 무대가 멈춰 있으면 신호를 자동으로 보내고,
초록 깃발을 눌러도 같은 신호가 나간다.

사용: build_sessions.py가 부른다.
"""
import json
from zipfile import ZipFile, ZIP_DEFLATED
import build_mext as bm

EID, CAT, NAME = 'ext_zetin_screen', 'cate_zetin_screen', 'ZETIN 로봇 화면'
DESCRIPTION = '로봇 화면(무대)이 보드 값을 읽는 확장. 블록은 예제 그림 안에서만 쓴다'
OPCODE = EID + '.value'
START = '로봇 화면'          # 무대 그림들을 시작하는 신호 이름
START_ID = 'zetinScreenStart'

STORE_JS = "(window.__zetinScreen = window.__zetinScreen || {v: {}, buf: [], used: 0, started: 0})"

def reader_js():
    return _READER.replace('__STORE__', STORE_JS).replace('__START__', START)


# 프레임: FF 55 [길이] 00 01 46 02 [이름 길이] 이름 [값 길이] 값 0D 0A   (길이 = 뒤따르는 바이트 수, 0D 0A 제외)
_READER = '''  const store = () => __STORE__;
  const parse = bytes => {
    const s = store(), b = s.buf;
    for (let i = 0; i < bytes.length; i++) b.push(bytes[i]);
    if (b.length > 2048) b.splice(0, b.length - 512);
    let at = 0, got = false;
    for (;;) {
      while (at < b.length && !(b[at] === 255 && (at + 1 >= b.length || b[at + 1] === 85))) at++;
      if (at + 3 > b.length) break;
      const len = b[at + 2], end = at + 3 + len;
      if (len < 6 || len > 40) { at += 2; continue; }
      if (end > b.length) break;
      const n = b[at + 7], v = b[at + 8 + n];
      if (b[at + 5] !== 70 || b[at + 6] !== 2 || len !== 6 + n + v) { at += 2; continue; }
      s.v[String.fromCharCode(...b.slice(at + 8, at + 8 + n))] =
        String.fromCharCode(...b.slice(at + 9 + n, at + 9 + n + v));
      got = true;
      at = end;
    }
    b.splice(0, at);
    return got;
  };
  const ExtHandler = {
    onRead: function (app, device) {
      if (!parse(new Uint8Array(device.readRaw(true)))) return;
      // 무대가 1.5초 동안 값을 안 읽었으면 멈춰 있는 것이다: 그림들을 신호로 시작한다
      const s = store(), now = Date.now();
      if (now - s.used < 1500 || now - s.started < 3000) return;
      s.started = now;
      app.workspace.broadcast('__START__');
    },
    onConnect: function () { const s = store(); s.v = {}; s.buf = []; },
    onDisconnect: function () { const s = store(); s.v = {}; s.buf = []; }
  };
'''

INDEX = '''(function (global, factory) {
  if (typeof define === "function" && define.amd) {
    define(["exports"], factory);
  } else if (typeof exports !== "undefined") {
    factory(exports);
  } else {
    var mod = { exports: {} };
    factory(mod.exports);
    global.unknown = mod.exports;
  }
})(this, function (_exports) {
  "use strict";
  Object.defineProperty(_exports, "__esModule", { value: true });
  const store = () => __STORE__;
  class ZetinScreenExtension {
    constructor() {
      this.funcs = {
        value: {
          onRun: function (args) {
            const s = store();
            s.used = Date.now();
            const x = s.v[args.NAME];
            return x === undefined ? '' : x;
          },
          onMonitor: function () {}
        }
      };
    }
    getInfo() {
      return {
        id: "__EID__", targets: [{ name: "sprites", options: { upload: {} } }], codeTypes: [],
        version: "__VERSION__", platform: ["mblockpc", "mblockweb"],
        categories: [{ name: "__CAT__", colors: ["#475467", "#3A4556", "#2D3746"], menuIconURI: "", blockIcon: null,
          blocks: [{ opcode: "value", blockType: "string", checkboxInFlyout: false, hidden: false, gap: 12,
            arguments: { NAME: { type: "string", defaultValue: "CM" } }, branchCount: 0,
            platform: ["mblockpc", "mblockweb"], handler: this.funcs.value }], menus: {} }],
        generators: [], translationMap: __TRANSLATION__, snippets: {}, generatorStartBlocks: [], feature: [],
        mustLoginBlocks: [], disabledOffline: [], disabledOnline: []
      };
    }
    getHandler() { return {}; }
  }
  _exports.default = ZetinScreenExtension;
});
'''


def build(out):
    with ZipFile(bm.TEMPLATE) as z:
        manifest = json.loads(z.read('manifest.json'))
        cover = z.read('imgs/default--cover.png')
    langs = list(manifest['name'])
    tr = {EID: NAME, 'extensionName': NAME, 'extensionDescription': DESCRIPTION, CAT: NAME,
          'value': '로봇 값 [NAME]'}
    index = INDEX
    for k, v in (('__STORE__', STORE_JS), ('__EID__', EID), ('__VERSION__', bm.VERSION), ('__CAT__', CAT),
                 ('__TRANSLATION__', json.dumps({la: tr for la in langs}, ensure_ascii=False))):
        index = index.replace(k, v)
    manifest.update(id=EID, name={la: NAME for la in langs}, description={la: DESCRIPTION for la in langs},
                    targets=['sprites'], main=EID + '/index.js', iconURL=EID + '/imgs/default--cover.png',
                    version=bm.VERSION, codeTypes=[], feature=[])
    with ZipFile(out, 'w', ZIP_DEFLATED) as z:
        z.writestr('manifest.json', bm.dump(manifest))
        z.writestr('index.js', index)
        z.writestr('imgs/default--cover.png', cover)
        for la in langs:
            z.writestr('i18n/' + la + '.json', bm.dump(tr))
    print('만듦:', out)
