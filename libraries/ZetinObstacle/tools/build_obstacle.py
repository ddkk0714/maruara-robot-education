#!/usr/bin/env python3
"""ZETIN 장애물(.mext) 빌드 — 팀 build_extensions.py(서보)와 같은 방식으로
작동이 확인된 ZETIN Motor 원본 컨테이너를 틀로 쓰고, 블록·소스만 바꾼다.

사용 (저장소 루트에서):
  python3 libraries/ZetinObstacle/tools/build_obstacle.py \
      <ZETIN_Servo_Development.zip 안의 extensions/reference/ZETIN_Motor_original.mext> ZETIN_Obstacle.mext

확장에 들어가는 소스: 이 폴더의 src/ZetinObstacle.h
  + mission/arduino_backup/mission_full/src 의 공유 헤더(센서·모터·서보, 핀맵 수정본)
"""
import json
import sys
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED

ROOT = Path(__file__).resolve().parents[1]
REPO = ROOT.parents[1]
SHARED = REPO / 'mission/arduino_backup/mission_full/src'
TEMPLATE = Path(sys.argv[1])
OUT = Path(sys.argv[2])

EID = 'ext_zetin_obstacle'
CAT = 'cate_zetin_obstacle'
NAME = 'ZETIN 장애물'
VERSION = '0.1.0'
COLORS = ['#E8663D', '#D45A33', '#BF4F2C']

DRIVE = {'include': ['"src/ZetinMotor.h"', '"src/ZetinObstacle.h"'],
         'declare': 'ZetinDrive drive;', 'setup': 'drive.begin();'}
SENSE = {'include': ['"src/ZetinObstacle.h"'], 'declare': '', 'setup': ''}

def num(v):
    return ('number', v, None)

def menu(default, items):
    return ('fieldMenu', default, items)

DIRS = [('오른쪽', '0'), ('왼쪽', '1')]
ARM = [('내리기', '0'), ('올리기', '1')]

# (opcode, 라벨, 종류, {인자: 정의}, 코드, 섹션)
SPECS = [
    ('zo_detect', '앞 [CM] cm 안에 장애물이 있나?', 'boolean',
     {'CM': num(15)}, 'zo_obstacleWithin(/*{CM}*/)', SENSE),
    ('zo_push', '장애물 밀어내기 [SEC] 초', 'command',
     {'SEC': num(1)}, 'zo_push(drive, /*{SEC}*/);', DRIVE),
    ('zo_arm_sweep', '로봇 팔로 장애물 치우기', 'command',
     {}, 'zo_armSweep(drive);', DRIVE),
    ('zo_arm', '로봇 팔 [POS]', 'command',
     {'POS': menu('0', ARM)}, 'zo_arm(drive, /*{POS}*/);', DRIVE),
    ('zo_detour', '장애물을 [DIR] 쪽으로 피해 가기', 'command',
     {'DIR': menu('0', DIRS)}, 'zo_detour(drive, /*{DIR}*/);', DRIVE),
    ('zo_find_line', '검은 선 찾을 때까지 앞으로 (최대 [SEC] 초)', 'command',
     {'SEC': num(3)}, 'zo_findLine(drive, /*{SEC}*/);', DRIVE),
    ('zo_wait_clear', '장애물이 [CM] cm 밖으로 사라질 때까지 기다리기 (최대 [SEC] 초)', 'command',
     {'CM': num(20), 'SEC': num(5)}, 'zo_waitUntilClear(drive, /*{CM}*/, /*{SEC}*/);', DRIVE),
    ('zo_set_arm', '⚙ 로봇 팔 각도: 기본 [HOME] 도, 치우기 [SWEEP] 도', 'command',
     {'HOME': num(90), 'SWEEP': num(170)}, 'zo_setArm(/*{HOME}*/, /*{SWEEP}*/);', SENSE),
    ('zo_set_detour', '⚙ 피해 가기 시간: 돌기 [TURN] 초, 비키기 [SIDE] 초, 지나가기 [PASS] 초', 'command',
     {'TURN': num(0.4), 'SIDE': num(0.8), 'PASS': num(1.2)},
     'zo_setDetour(/*{TURN}*/, /*{SIDE}*/, /*{PASS}*/);', SENSE),
    ('zo_set_speed', '⚙ 장애물 동작 속도: 돌기 [TURN] %, 직진 [FWD] %', 'command',
     {'TURN': num(45), 'FWD': num(30)}, 'zo_setSpeed(/*{TURN}*/, /*{FWD}*/);', SENSE),
    ('zo_set_line', '⚙ 검은 선 기준값 [VAL]', 'command',
     {'VAL': num(500)}, 'zo_setLineThreshold(/*{VAL}*/);', SENSE),
]


def dump(x):
    return json.dumps(x, ensure_ascii=False, indent=2)


with ZipFile(TEMPLATE) as z:
    original = {n: z.read(n) for n in z.namelist() if not n.endswith('/')}
runtime = original['index.js'].decode()
manifest = json.loads(original['manifest.json'])
backup_ext = json.loads(original['data.bak/ext.json'])
languages = list(manifest['name'])

files = {str(p.relative_to(SHARED)): p for p in SHARED.rglob('*') if p.is_file()}
files['ZetinObstacle.h'] = ROOT / 'src/ZetinObstacle.h'
sources = [{'filename': 'src/' + k, 'code': files[k].read_text()} for k in sorted(files)]

translation = {EID: NAME, 'extensionName': NAME,
               'extensionDescription': '3회차 장애물 미션: 감지·밀어내기·로봇 팔·피해 가기 (업로드 모드)',
               CAT: NAME}
blocks, backup_blocks, menus = [], [], {}
for opcode, label, kind, args, code, sec in SPECS:
    arguments, bargs = {}, []
    builder_label = label
    for key, (atype, default, items) in args.items():
        if atype == 'number':
            arguments[key] = {'type': 'number', 'defaultValue': default}
            builder_label = builder_label.replace('[' + key + ']', '@[Number](number)')
            bargs.append({'type': 'number', 'name': key, 'val': str(default)})
        else:
            mkey = opcode + '_' + key.upper()
            arguments[key] = {'type': 'fieldMenu', 'defaultValue': default, 'menu': mkey}
            menus[mkey] = []
            for i, (text, value) in enumerate(items):
                tkey = mkey + '_' + str(i)
                translation[tkey] = text
                menus[mkey].append({'text': tkey, 'value': value})
            builder_label = builder_label.replace('[' + key + ']', '@[Dropdown](fieldMenu)')
            bargs.append({'type': 'fieldMenu', 'name': key, 'val': default,
                          'menus': [{'text': t, 'value': v} for t, v in items]})
    translation[opcode] = label
    sections = {'include': list(sec['include']), 'declare': sec['declare'], 'setup': sec['setup']}
    blocks.append({'opcode': opcode, 'blockType': kind, 'checkboxInFlyout': False,
                   'gap': 12, 'arguments': arguments, 'branchCount': 0,
                   'codes': {'arduinoc': {'code': code, 'sections': sections}}})
    backup_blocks.append({'eid': EID, 'cid': CAT, 'name': builder_label,
        'opcode': opcode, 'blockType': kind, 'checkboxInFlyout': False,
        'gap': 12, 'disableOnline': False, 'disableOffline': False,
        'generatorCode': False, 'blockState': 'complete',
        'handler': {'onRun': '(args, app, device, block) => {}'},
        'codes': {'arduinoc': dict(sections, lib='', code=code, _loop='')},
        'args': bargs})
translations = {lang: dict(translation) for lang in languages}

category = {'name': CAT, 'colors': COLORS, 'menuIconURI': '', 'blockIcon': None,
            'blocks': blocks, 'menus': menus}
category_js = dump(category)
for opcode, *_ in SPECS:
    needle = '"opcode": ' + json.dumps(opcode)
    category_js = category_js.replace(needle, needle + ', "handler": this.funcs.' + opcode)

prefix = runtime[:runtime.index('  const disableBlocks = ')]
generators = runtime[runtime.index('  const codeSnippets = '):runtime.index('  const extSources = ')]
events = runtime[runtime.index('  const extFacePanels = '):runtime.index('  class ExtExt9Ccf4Bc7')]
old_class = runtime[runtime.index('  class ExtExt9Ccf4Bc7'):runtime.index('  var _default = ')]
constructor = old_class[old_class.index('    constructor()'):old_class.index('    getInfo()')]
start = constructor.index('      this.funcs = {')
constructor = constructor[:start] + '''      this.funcs = {};
      for (const opcode of OPCODES) {
        this.funcs[opcode] = { onRun: () => undefined };
      }
    }

'''
constructor = constructor.replace('ext_9ccf4bc7', EID)
targets = ['arduino_uno', 'arduino_uno_r3']
info = {'id': EID, 'targets': [{'name': t, 'options': {'upload': {
    'middlewares': [{'name': 'arduino', 'params': {'sources': '__SOURCES__'}}]}}}
    for t in targets], 'codeTypes': ['arduinoc'], 'version': VERSION,
    'platform': ['mblockpc', 'mblockweb'], 'categories': '__CATEGORY__',
    'generators': '__GENERATORS__', 'translationMap': '__TRANSLATION__',
    'snippets': '__SNIPPETS__', 'generatorStartBlocks': [], 'feature': ['worker'],
    'mustLoginBlocks': [], 'disabledOffline': [], 'disabledOnline': []}
info_js = dump(info)
for token, value in {'__SOURCES__': 'extSources.arduino', '__CATEGORY__': '[' + category_js + ']',
                     '__GENERATORS__': 'extGenerators', '__TRANSLATION__': 'extTranslationMap',
                     '__SNIPPETS__': 'codeSnippets'}.items():
    info_js = info_js.replace('"' + token + '"', value)
compiled = prefix + '\n  const OPCODES = ' + dump([s[0] for s in SPECS]) + ';\n'
compiled += '  const disableBlocks = {debug: OPCODES, upload: []};\n'
compiled += '  const mustLoginBlocks = [];\n  const extTranslationMap = ' + dump(translations) + ';\n'
compiled += generators + '\n  const extSources = ' + dump({'arduino': sources}) + ';\n' + events
compiled += '  class ZetinObstacleExtension {\n' + constructor
compiled += '    getInfo() { return ' + info_js + '; }\n'
compiled += '    getHandler() { return ExtHandler; }\n  }\n'
compiled += '  _exports.default = ZetinObstacleExtension;\n});\n'

worker = original['handlerProxy.js'].decode()
begin = worker.index('const e={BLOCK_')
end = worker.index(',r={onLoad', begin)
worker = worker[:begin] + 'const e={' + ','.join(op + ':{onRun:()=>{}}' for op, *_ in SPECS) + '}' + worker[end:]

manifest.update(id=EID, name={lang: NAME for lang in languages},
    description={lang: translation['extensionDescription'] for lang in languages},
    targets=targets, main=EID + '/index.js', iconURL=EID + '/imgs/default--cover.png',
    version=VERSION)
backup_ext.update(identify=EID, name=NAME, version=VERSION, targets=targets)
backup_ext.pop('id', None)
backup_ext['generator']['arduinoc']['sources'] = [
    {'name': s['filename'], 'url': s['filename'], 'fileData': s['code']} for s in sources]
entries = {'manifest.json': dump(manifest), 'index.js': compiled,
    'handlerProxy.js': worker, 'data.bak/ext.json': dump(backup_ext),
    'data.bak/categroy.json': dump([{'identify': CAT, 'name': NAME,
        'colors': COLORS[0], 'id': CAT, 'eid': EID, 'sort': 999}]),
    'data.bak/block.json': dump(backup_blocks), 'data.bak/translate.json': '[]',
    'data.bak/facepanel.json': '[]',
    'imgs/default--cover.png': original['imgs/default--cover.png']}
for lang in languages:
    entries['i18n/' + lang + '.json'] = dump(translation)
for s in sources:
    entries[s['filename']] = s['code']
with ZipFile(OUT, 'w', ZIP_DEFLATED) as z:
    for name, value in entries.items():
        z.writestr(name, value.encode() if isinstance(value, str) else value)
(ROOT / 'tools/obstacle-blocks.json').write_text(dump(backup_blocks) + '\n')
print('Built', OUT, 'blocks:', len(SPECS), 'sources:', len(sources))
