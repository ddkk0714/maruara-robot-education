#!/usr/bin/env python3
"""ZETIN 로봇 v2 mBlock 확장(ZETIN_Robot.mext) 만들기.

v1의 build_line.py / build_obstacle.py와 같은 방식이다.
작동이 확인된 ZETIN Motor 컨테이너(tools/template_motor.mext, git 513abd0)를 틀로 쓰고
블록·소스만 바꾼다.

v1과 다른 점
  - 확장이 하나뿐이다 (모터·센서·서보·선·신호등·장애물 블록 전부).
  - 소스는 ZetinRobot/src/ZetinRobot.h 하나뿐이다. .cpp가 없다.
    (mBlock은 확장마다 .cpp를 따로 컴파일해 링크한다. v1에서 Servo.cpp 중복 링크 에러가 났다.)

사용 (zetin_v2 폴더에서):
  python tools/build_mext.py            → ZETIN_Robot.mext
Windows에서는 PYTHONUTF8=1 이 필요할 수 있다.
"""
import json
import sys
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED

import board_baud

V2 = Path(__file__).resolve().parents[1]
TEMPLATE = V2 / 'tools' / 'template_motor.mext'
HEADER = V2 / 'ZetinRobot' / 'src' / 'ZetinRobot.h'
OUT = Path(sys.argv[1]) if len(sys.argv) > 1 else V2 / 'ZETIN_Robot.mext'

EID = 'ext_zetin_robot'
CAT = 'cate_zetin_robot'
NAME = 'ZETIN 로봇'
VERSION = '2.7.4'
COLORS = ['#2E9E6A', '#278A5C', '#1F7550']
DESCRIPTION = '마루아라 ZETIN 로봇 블록 (모터·센서·팔·선 따라가기·신호등·장애물, 업로드 모드)'
CLASS = 'ZetinRobotExtension'

SEC = {'include': ['"src/ZetinRobot.h"'], 'declare': '', 'setup': 'zr_begin();'}
SEC_SERIAL = {'include': ['"src/ZetinRobot.h"'], 'declare': '',
              'setup': 'zr_begin();\nSerial.begin(115200);'}  # mBlock은 UNO와 115200으로 통신한다
# 로봇 화면 켜기: 할 일은 setup과 _loop에 들어간다. 그래서 '시작될 때' 묶음을 따로 만들어 놓아도
# (다른 묶음이 끝없이 반복해도) 켜지고, 기다리는 동안에도 값이 나온다.
SEC_SCREEN = dict(SEC_SERIAL, setup=SEC_SERIAL['setup'] + '\nzr_screenOn() = true;', _loop='zr_idle();')


def num(v):
    return ('number', v, None)


def menu(default, items):
    return ('fieldMenu', default, items)


SIDES = [('왼쪽', '0'), ('오른쪽', '1')]
WHEEL_DIRS = [('앞으로', '0'), ('뒤로', '1')]
DRIVES = [('앞으로', '0'), ('뒤로', '1'), ('제자리 왼쪽 돌기', '2'), ('제자리 오른쪽 돌기', '3')]
MOVES = [('앞으로 가기', '0'), ('왼쪽으로 꺾기', '1'), ('오른쪽으로 꺾기', '2'), ('멈추기', '3')]
LIGHTS = [('빨간 불', '1'), ('초록 불', '2')]
ARMS = [('올리기', '0'), ('내리기', '1')]
DETOURS = [('오른쪽', '1'), ('왼쪽', '0')]
SWAPS = [('그대로', '0'), ('바꾸기', '1')]
INVERTS = [('그대로', '0'), ('뒤집기', '1')]
STARTS = [('손을 초음파 앞에', '0'), ('파란 카드를 컬러 센서에', '1')]

# (opcode, 라벨, 종류, {인자: 정의}, 코드, 섹션)
ALL_SPECS = SPECS = [
    # ---- ⚙ 설정 (멘토용) ----
    ('zr_set_wheels', '⚙ 바퀴 설정: 좌우 [SWAP], 왼쪽 방향 [INVL], 오른쪽 방향 [INVR]', 'command',
     {'SWAP': menu('0', SWAPS), 'INVL': menu('0', INVERTS), 'INVR': menu('0', INVERTS)},
     'zr_setWheelConfig(/*{SWAP}*/, /*{INVL}*/, /*{INVR}*/);', SEC),
    ('zr_set_trim', '⚙ 직진 맞추기: 왼쪽 바퀴 [L] %, 오른쪽 바퀴 [R] %', 'command',
     {'L': num(100), 'R': num(100)}, 'zr_setTrim(/*{L}*/, /*{R}*/);', SEC),
    ('zr_set_line', '⚙ 검은 선 기준 숫자 [VAL]', 'command',
     {'VAL': num(90)}, 'zr_setLineThreshold(/*{VAL}*/);', SEC),
    ('zr_set_line_lr', '⚙ 검은 선 기준 숫자: 왼쪽 [L], 오른쪽 [R]', 'command',
     {'L': num(90), 'R': num(90)}, 'zr_setLineThresholds(/*{L}*/, /*{R}*/);', SEC),
    ('zr_set_line_speed', '⚙ 선 따라가기 빠르기: 갈 때 [GO] %, 꺾을 때 [TURN] %', 'command',
     {'GO': num(30), 'TURN': num(10)}, 'zr_setLineSpeed(/*{GO}*/, /*{TURN}*/);', SEC),
    ('zr_set_ir_range', '⚙ IR 범위: 왼쪽 흰 [WL] 검 [BL], 오른쪽 흰 [WR] 검 [BR]', 'command',
     {'WL': num(22), 'BL': num(150), 'WR': num(22), 'BR': num(270)},
     'zr_setIrRange(/*{WL}*/, /*{BL}*/, /*{WR}*/, /*{BR}*/);', SEC),
    ('zr_set_smooth', '⚙ 부드럽게 따라가기: 기본 [BASE] %, 꺾는 세기 [GAIN] %', 'command',
     {'BASE': num(30), 'GAIN': num(20)}, 'zr_setSmooth(/*{BASE}*/, /*{GAIN}*/);', SEC),
    ('zr_set_arm', '⚙ 팔 각도: 처음 [HOME] 도, 치울 때 [SWEEP] 도', 'command',
     {'HOME': num(90), 'SWEEP': num(0)}, 'zr_setArm(/*{HOME}*/, /*{SWEEP}*/);', SEC),
    ('zr_set_arm_speed', '⚙ 팔 빠르기: 1도에 [MS] 밀리초 (클수록 천천히)', 'command',
     {'MS': num(10)}, 'zr_setArmSpeed(/*{MS}*/);', SEC),
    ('zr_set_detour', '⚙ 피해 가기 시간: 돌기 [TURN] 초, 옆으로 [SIDE] 초, 지나가기 [PASS] 초', 'command',
     {'TURN': num(0.4), 'SIDE': num(0.8), 'PASS': num(1.2)},
     'zr_setDetour(/*{TURN}*/, /*{SIDE}*/, /*{PASS}*/);', SEC),
    ('zr_set_obstacle_speed', '⚙ 장애물 빠르기: 돌 때 [SPIN] %, 갈 때 [GO] %', 'command',
     {'SPIN': num(45), 'GO': num(30)}, 'zr_setObstacleSpeed(/*{SPIN}*/, /*{GO}*/);', SEC),
    ('zr_set_color', '⚙ 색 판단 기준: 빨강 [R] %, 초록 [G] % (클수록 엄격)', 'command',
     {'R': num(45), 'G': num(42)}, 'zr_setColorThreshold(1, /*{R}*/); zr_setColorThreshold(2, /*{G}*/);', SEC),
    # ---- 출발 ----
    ('zr_wait_start', '출발 신호 기다리기: [MODE] 대면 [SEC] 초 뒤 출발', 'command',
     {'MODE': menu('0', STARTS), 'SEC': num(3)}, 'zr_waitStart(/*{MODE}*/, /*{SEC}*/);', SEC),
    # ---- 움직이기 ----
    ('zr_drive', '로봇 [DIR] [PCT] %', 'command',
     {'DIR': menu('0', DRIVES), 'PCT': num(40)}, 'zr_drive(/*{DIR}*/, /*{PCT}*/);', SEC),
    ('zr_drive_for', '로봇 [DIR] [PCT] % 로 [SEC] 초 움직이기', 'command',
     {'DIR': menu('0', DRIVES), 'PCT': num(40), 'SEC': num(1)},
     'zr_driveFor(/*{DIR}*/, /*{PCT}*/, /*{SEC}*/);', SEC),
    ('zr_wheel', '[SIDE] 바퀴 [DIR] [PCT] %', 'command',
     {'SIDE': menu('0', SIDES), 'DIR': menu('0', WHEEL_DIRS), 'PCT': num(40)},
     'zr_wheel(/*{SIDE}*/, /*{DIR}*/, /*{PCT}*/);', SEC),
    ('zr_stop', '로봇 멈추기', 'command', {}, 'zr_stop();', SEC),
    # ---- 센서 ----
    ('zr_ir_value', '[SIDE] IR 센서 숫자', 'number',
     {'SIDE': menu('0', SIDES)}, 'zr_irValue(/*{SIDE}*/)', SEC),
    ('zr_sees_line', '[SIDE] 센서에 검은 선이 보여?', 'boolean',
     {'SIDE': menu('0', SIDES)}, 'zr_seesLine(/*{SIDE}*/)', SEC),
    ('zr_blackness', '[SIDE] 센서 검은 정도 (0~100)', 'number',
     {'SIDE': menu('0', SIDES)}, 'zr_blackness(/*{SIDE}*/)', SEC),
    ('zr_distance', '앞 물건까지 거리 (cm)', 'number', {}, 'zr_distance()', SEC),
    ('zr_obstacle', '앞 [CM] cm 안에 물건이 있어?', 'boolean',
     {'CM': num(15)}, 'zr_obstacleWithin(/*{CM}*/)', SEC),
    ('zr_light_is', '신호등이 [LIGHT] 이야?', 'boolean',
     {'LIGHT': menu('1', LIGHTS)}, 'zr_colorIs(/*{LIGHT}*/)', SEC),
    ('zr_color_code', '보이는 색 번호 (0 없음 1 빨강 2 초록 3 파랑)', 'number', {}, 'zr_colorCode()', SEC),
    # ---- 선 따라가기 (2회차) ----
    ('zr_follow_line', '검은 선 따라가기', 'command', {}, 'zr_followLine();', SEC),
    ('zr_follow_smooth', '검은 선 부드럽게 따라가기', 'command', {}, 'zr_followLineSmooth();', SEC),
    ('zr_move', '로봇 [MOVE]', 'command',
     {'MOVE': menu('0', MOVES)}, 'zr_move(/*{MOVE}*/);', SEC),
    ('zr_find_line', '검은 선 나올 때까지 앞으로 가기 (최대 [SEC] 초)', 'command',
     {'SEC': num(3)}, 'zr_findLine(/*{SEC}*/);', SEC),
    # ---- 신호등 (4회차) ----
    ('zr_wait_red', '빨간 불이면 초록 불 나올 때까지 기다리기 (최대 [SEC] 초)', 'command',
     {'SEC': num(20)}, 'zr_waitRedLight(/*{SEC}*/);', SEC),
    # ---- 장애물 (3회차) ----
    ('zr_arm_sweep', '팔로 물건 치우기', 'command', {}, 'zr_armSweep();', SEC),
    ('zr_arm', '팔 [POS]', 'command', {'POS': menu('0', ARMS)}, 'zr_arm(/*{POS}*/);', SEC),
    ('zr_arm_angle', '팔 [ANGLE] 도로 움직이기', 'command',
     {'ANGLE': num(90)}, 'zr_armAngle(/*{ANGLE}*/);', SEC),
    ('zr_wait_clear', '물건이 [CM] cm보다 멀어질 때까지 기다리기 (최대 [SEC] 초)', 'command',
     {'CM': num(20), 'SEC': num(5)}, 'zr_waitClear(/*{CM}*/, /*{SEC}*/);', SEC),
    ('zr_push', '물건 밀기 [SEC] 초 동안', 'command',
     {'SEC': num(1)}, 'zr_push(/*{SEC}*/);', SEC),
    ('zr_detour', '[DIR] 으로 피해 가기', 'command',
     {'DIR': menu('1', DETOURS)}, 'zr_detour(/*{DIR}*/);', SEC),
    # ---- 확인용 ----
    ('zr_print', '센서 값 시리얼 모니터로 보내기', 'command', {}, 'zr_printSensors();', SEC_SERIAL),
]


# 수업 확장용 쉬운 블록. ZETIN_Robot.mext에는 넣지 않는다 (build_sessions.py가 쓴다).
EASY_DIRS = [('앞으로', '0'), ('뒤로', '1'), ('왼쪽으로', '2'), ('오른쪽으로', '3')]
WAYS = [('밀어내기', '0'), ('팔로 치우기', '1'), ('피해 가기', '2')]
SAVE = ' zr_saveSettings();'
EASY_SPECS = [
    # ---- 학생용 9개 ----
    ('ze_screen', '로봇 화면 켜기', 'command', {}, ';', SEC_SCREEN),
    ('ze_start', '손을 대면 출발하기', 'command', {}, 'zr_waitStart(0, 3);', SEC),
    ('ze_go', '로봇 [DIR] 가기, 빠르기 [PCT]', 'command',
     {'DIR': menu('0', EASY_DIRS), 'PCT': num(30)}, 'zr_easyGo(/*{DIR}*/, /*{PCT}*/);', SEC),
    ('ze_stop', '로봇 멈추기', 'command', {}, 'zr_stop();', SEC),
    ('ze_black', '[SIDE] 바닥에 검은 선이 보여?', 'boolean',
     {'SIDE': menu('0', SIDES)}, 'zr_seesLine(/*{SIDE}*/)', SEC),
    ('ze_follow', '검은 선 따라가기', 'command', {}, 'zr_followLine();', SEC),
    ('ze_near', '앞에 물건이 있어? [CM] cm 안에', 'boolean',
     {'CM': num(15)}, 'zr_obstacleWithin(/*{CM}*/)', SEC),
    ('ze_clear', '물건 [WAY]', 'command',
     {'WAY': menu('1', WAYS)}, 'zr_easyClear(/*{WAY}*/);', SEC),
    ('ze_light', '신호등이 [LIGHT] 이야?', 'boolean',
     {'LIGHT': menu('1', LIGHTS)}, 'zr_colorIs(/*{LIGHT}*/)', SEC),
    ('ze_wait_green', '초록 불까지 멈춰서 기다리기', 'command', {}, 'zr_easyWaitGreen();', SEC),
    # ---- 멘토용 8개 (값은 로봇에 저장된다) ----
    ('zm_print', '⚙ 센서 값 보기', 'command', {}, 'zr_mentorPrint();', SEC_SERIAL),
    ('zm_trim', '⚙ 직진 맞추기: 왼쪽 [L] %, 오른쪽 [R] %', 'command',
     {'L': num(100), 'R': num(100)}, 'zr_setTrim(/*{L}*/, /*{R}*/);' + SAVE, SEC),
    # 로봇 화면(앞에서 본 그림)과 같은 순서: 화면 왼쪽 = 로봇의 오른쪽 센서
    ('zm_line', '⚙ 검은 선 기준: 화면 왼쪽 [R], 화면 오른쪽 [L]', 'command',
     {'R': num(90), 'L': num(90)}, 'zr_setLineThresholds(/*{L}*/, /*{R}*/);' + SAVE, SEC),
    ('zm_speed', '⚙ 선 따라가기 빠르기: 갈 때 [GO] %, 꺾을 때 [TURN] %', 'command',
     {'GO': num(30), 'TURN': num(10)}, 'zr_setLineSpeed(/*{GO}*/, /*{TURN}*/);' + SAVE, SEC),
    ('zm_arm', '⚙ 팔 각도: 처음 [HOME] 도, 치울 때 [SWEEP] 도', 'command',
     {'HOME': num(90), 'SWEEP': num(0)}, 'zr_setArm(/*{HOME}*/, /*{SWEEP}*/);' + SAVE, SEC),
    ('zm_detour', '⚙ 피해 가기 시간: 돌기 [TURN] 초, 옆으로 [SIDE] 초, 지나가기 [PASS] 초', 'command',
     {'TURN': num(0.4), 'SIDE': num(0.8), 'PASS': num(1.2)},
     'zr_setDetour(/*{TURN}*/, /*{SIDE}*/, /*{PASS}*/);' + SAVE, SEC),
    ('zm_color', '⚙ 신호등 색 기준: 빨강 [R] %, 초록 [G] %', 'command',
     {'R': num(45), 'G': num(42)},
     'zr_setColorThreshold(1, /*{R}*/); zr_setColorThreshold(2, /*{G}*/);' + SAVE, SEC),
]


def dump(x):
    return json.dumps(x, ensure_ascii=False, indent=2)


def build(out=OUT, eid=EID, cat=CAT, name=NAME, colors=COLORS, description=DESCRIPTION,
          cls=CLASS, opcodes=None, write_blocks_json=True, handler=None):
    """opcodes를 주면 그 블록만, 그 순서대로 넣은 확장을 만든다 (회차별 확장용).
    handler를 주면 웹 워커 없이 그 ExtHandler 코드를 쓴다 (screen_ext.py)."""
    EID, CAT, NAME, COLORS, DESCRIPTION, CLASS, OUT = eid, cat, name, colors, description, cls, out
    by_op = {s[0]: s for s in ALL_SPECS + EASY_SPECS}
    SPECS = [by_op[o] for o in opcodes] if opcodes else list(ALL_SPECS)
    with ZipFile(TEMPLATE) as z:
        original = {n: z.read(n) for n in z.namelist() if not n.endswith('/')}
    runtime = original['index.js'].decode()
    manifest = json.loads(original['manifest.json'])
    backup_ext = json.loads(original['data.bak/ext.json'])
    languages = list(manifest['name'])

    code = HEADER.read_text(encoding='utf-8').replace('\r\n', '\n')
    if '.cpp' in ''.join(p.name for p in HEADER.parent.iterdir()):
        raise SystemExit('src 폴더에 .cpp가 있으면 안 된다 (mBlock 중복 링크)')
    sources = [{'filename': 'src/ZetinRobot.h', 'code': code}]

    translation = {EID: NAME, 'extensionName': NAME, 'extensionDescription': DESCRIPTION, CAT: NAME}
    blocks, backup_blocks, menus = [], [], {}
    for opcode, label, kind, args, gen, sec in SPECS:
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
        if sec.get('_loop'):
            sections['_loop'] = sec['_loop']
        blocks.append({'opcode': opcode, 'blockType': kind, 'checkboxInFlyout': False,
                       'gap': 12, 'arguments': arguments, 'branchCount': 0,
                       'codes': {'arduinoc': {'code': gen, 'sections': sections}}})
        backup_blocks.append({'eid': EID, 'cid': CAT, 'name': builder_label,
            'opcode': opcode, 'blockType': kind, 'checkboxInFlyout': False,
            'gap': 12, 'disableOnline': False, 'disableOffline': False,
            'generatorCode': False, 'blockState': 'complete',
            'handler': {'onRun': '(args, app, device, block) => {}'},
            'codes': {'arduinoc': dict(sections, lib='', code=gen, _loop=sec.get('_loop', ''))},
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
    if handler:
        events = handler + '\n'
        constructor = constructor[:constructor.index("      const handlerProxyUrl")] + constructor[constructor.index('      this.funcs = {}'):]
    events += board_baud.JS
    targets = ['arduino_uno', 'arduino_uno_r3']
    info = {'id': EID, 'targets': [{'name': t, 'options': {'upload': {
        'middlewares': [{'name': 'arduino', 'params': {'sources': '__SOURCES__'}}]}}}
        for t in targets], 'codeTypes': ['arduinoc'], 'version': VERSION,
        'platform': ['mblockpc', 'mblockweb'], 'categories': '__CATEGORY__',
        'generators': '__GENERATORS__', 'translationMap': '__TRANSLATION__',
        'snippets': '__SNIPPETS__', 'generatorStartBlocks': [], 'feature': [] if handler else ['worker'],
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
    compiled += '  class ' + CLASS + ' {\n' + constructor
    compiled += '    getInfo() { return ' + info_js + '; }\n'
    compiled += '    getHandler() { return ExtHandler; }\n  }\n'
    compiled += '  _exports.default = ' + CLASS + ';\n});\n'

    worker = original['handlerProxy.js'].decode()
    begin = worker.index('const e={BLOCK_')
    end = worker.index(',r={onLoad', begin)
    worker = worker[:begin] + 'const e={' + ','.join(op + ':{onRun:()=>{}}' for op, *_ in SPECS) + '}' + worker[end:]

    manifest.update(id=EID, name={lang: NAME for lang in languages},
        description={lang: DESCRIPTION for lang in languages},
        targets=targets, main=EID + '/index.js', iconURL=EID + '/imgs/default--cover.png',
        version=VERSION)
    if handler:
        manifest['feature'] = []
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
    if write_blocks_json:
        (V2 / 'tools' / 'blocks.json').write_text(dump(
            [{'opcode': o, 'label': l, 'type': k, 'code': g} for o, l, k, _, g, _ in SPECS]) + '\n',
            encoding='utf-8')
    print('만듦:', OUT, '블록', len(SPECS), '개, 소스', len(sources), '개')


if __name__ == '__main__':
    build()
