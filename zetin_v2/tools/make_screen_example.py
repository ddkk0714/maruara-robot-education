#!/usr/bin/env python3
"""로봇 화면이 있는 예제 만들기 (목록은 make_session_examples.py의 EXAMPLES).

UNO가 보낸 센서 값을 mBlock 무대의 로봇 그림 위, 실제 센서 자리에 보여 준다.
  장치: '로봇 화면 켜기' 묶음 (ZETIN 2회차 선). 무대는 ZETIN 로봇 화면 확장으로 값을 읽는다 (screen_ext.py). 본 프로그램과 따로 둔다
  무대: 로봇, 거리 말풍선, 센서 아래 바닥 3칸과 IR 숫자, 신호등, 로봇이 할 일
        연결 안 된 센서는 X, 날개는 서보 각도만큼 앞으로 열린다

로봇을 앞에서 본 그림이라 로봇의 왼쪽 센서는 화면 오른쪽에 있다.

사용 (zetin_v2 폴더에서):  python tools/make_screen_example.py
"""
import re
import math
import hashlib
import json
from zipfile import ZipFile, ZIP_DEFLATED

import make_session_examples as me
import screen_ext

INK, MUTE = '#2B3038', '#8A93A0'

# 로봇은 CAD 정면도(1회 캡처, 877x673)의 좌표를 그대로 쓰고 K배로 줄인다
K, OX, OY = 0.47, 24 - 150 * 0.47, 12 - 35 * 0.47


def sx(cad):
    return cad * K + OX


RX, CX, LX = sx(334), sx(426), sx(518)      # 화면 x: 오른쪽 IR, 컬러, 왼쪽 IR (앞에서 본 방향)
FLOOR_Y = 318


def svg(w, h, body):
    return ('<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d">%s</svg>'
            % (w, h, w, h, body)).encode()


def text(x, y, size, s, fill=INK):
    return ('<text x="%s" y="%s" font-size="%s" fill="%s" font-weight="bold" font-family="Sans Serif" '
            'text-anchor="middle">%s</text>' % (x, y, size, fill, s))


# ---------- 로봇 (CAD 좌표) ----------
def wheel(x, w):
    rows = ''.join('<path d="M%d %d l%d 9 M%d %d l%d 9" stroke="#4A505A" stroke-width="5"/>'
                   % (x + 5, y, w / 2 - 7, x + w / 2 + 3, y, w / 2 - 8) for y in range(438, 606, 17))
    return '<rect x="%d" y="427" width="%d" height="193" rx="12" fill="#262A31"/>%s' % (x, w, rows)


def eye(x, ring):
    dots = ''.join('<circle cx="%.1f" cy="%.1f" r="2.1" fill="#4A505A"/>' % (x + i * 6, 171 + j * 6)
                   for i in range(-3, 4) for j in range(-3, 4) if i * i + j * j <= 9)
    return '<circle cx="%d" cy="171" r="25" fill="#C5CAD1" stroke="%s" stroke-width="5"/>%s' % (x, ring, dots)


def robot(ring):
    return svg(278, 300, '<g transform="translate(%.2f %.2f) scale(%s)">' % (OX - 16, OY, K)
        + wheel(149, 78) + wheel(627, 78)
        # 바닥 센서와 볼캐스터 자리
        + '<rect x="318" y="590" width="32" height="18" rx="4" fill="#262A31"/><rect x="502" y="590" width="32" height="18" rx="4" fill="#262A31"/>'
        + '<rect x="384" y="590" width="84" height="13" fill="#262A31"/><rect x="405" y="600" width="42" height="13" rx="5" fill="#4A505A"/>'
        + '<rect x="358" y="244" width="136" height="28" fill="#262A31"/>'
        # 몸통
        + '<path d="M199 304 Q199 267 236 267 H616 Q653 267 653 304 V575 Q653 592 636 592 H216 Q199 592 199 575 Z" fill="#DEDACE"/>'
        + '<path d="M199 304 Q199 267 236 267 H616 Q653 267 653 304 V314 H199 Z" fill="#EBE8DF"/>'
        + '<path d="M199 553 H653 V575 Q653 592 636 592 H216 Q199 592 199 575 Z" fill="#E4703A"/>'
        # 팔 홈, 팔, 앞면 구멍 두 개
        + '<path d="M199 392 H300 Q308 392 308 400 V455 H199 Z" fill="#3A3F48"/>'
        + '<rect x="308" y="505" width="33" height="23" rx="3" fill="#3A3F48"/><rect x="512" y="505" width="33" height="23" rx="3" fill="#3A3F48"/>'
        # 머리
        + '<path d="M262 212 V170 C264 84 340 35 426 35 C512 35 588 84 590 170 V212 Z" fill="#EBE8DF"/>'
        + '<path d="M271 212 V172 C275 94 346 45 426 45 C506 45 577 94 581 172 V212 Z" fill="#5E636B"/>'
        + '<path d="M426 45 C506 45 577 94 581 172 V212 H500 C520 140 480 80 400 47 Z" fill="#FFFFFF" opacity="0.06"/>'
        + eye(388, ring) + eye(465, ring)
        + '<rect x="352" y="112" width="60" height="17" rx="8.5" fill="#5A3A2C" transform="rotate(17 382 120)"/>'
        + '<rect x="441" y="112" width="60" height="17" rx="8.5" fill="#5A3A2C" transform="rotate(-17 471 120)"/>'
        + '<rect x="255" y="210" width="342" height="39" rx="16" fill="#EBE8DF"/><path d="M255 228 H597 V233 Q597 249 581 249 H271 Q255 249 255 233 Z" fill="#D3CEC0"/>'
        + '</g>')


# ---------- 날개(팔) ----------
# 왼쪽 끝(CAD 268, 421)의 세로 축을 경첩으로, 문처럼 앞으로 열린다. 각도마다 원근감 있게 그려 둔다.
WX, WY = 268, 421
WING_STEP, WING_MAX = 5, 120                 # 그림 간격, 가장 많이 열린 각도 (도)
EYE_X, EYE_Y, EYE_D = 426, 330, 1000         # 보는 사람의 눈: 로봇 가운데, 조금 위, 1000 앞
THICK = 16                                   # 날개 두께
WCX, WCY = 130, 60                           # 그림 안에서 경첩 자리 (px)
WING_PATH = ('M309 398 C340 392 355 376 390 371 C440 363 490 361 530 362 C580 364 612 384 614 410 C615 428 606 431 584 430 C577 438 583 448 578 460 C560 464 548 450 538 457 C530 466 534 480 524 486 C508 484 500 470 486 474 C476 480 474 496 465 500 C450 498 442 484 428 485 C414 488 412 504 402 506 C388 502 380 487 364 488 C350 490 346 499 334 497 C318 484 312 464 298 448 C284 440 262 446 250 434 C240 418 246 400 262 398')


def wing_outline():
    n = [float(v) for v in re.findall(r'[0-9.]+', WING_PATH)]
    p = list(zip(n[::2], n[1::2]))
    out = []
    for i in range(0, len(p) - 1, 3):
        for t in (j / 6 for j in range(6)):
            w = ((1 - t) ** 3, 3 * t * (1 - t) ** 2, 3 * t * t * (1 - t), t ** 3)
            out.append(tuple(sum(w[k] * p[i + k][c] for k in range(4)) for c in (0, 1)))
    return out


def wing(deg):
    ca, sa = math.cos(math.radians(deg)), math.sin(math.radians(deg))

    def view(x, y, back):                    # 날개 위의 점 -> 그림 좌표, 앞으로 나온 거리
        u, v = x - WX, -THICK if back else 0
        X, Z = WX + u * ca - v * sa, u * sa + v * ca
        f = EYE_D / (EYE_D - Z)
        return ((EYE_X + (X - EYE_X) * f - WX) * K + WCX, (EYE_Y + (y - EYE_Y) * f - WY) * K + WCY, Z)

    def poly(pts, fill, line):
        return '<path d="M%s Z" fill="%s" stroke="%s" stroke-width="1.6" stroke-linejoin="round"/>' % (
            ' L'.join('%.1f %.1f' % q[:2] for q in pts), fill, line)

    o = wing_outline()
    front, back = [view(x, y, False) for x, y in o], [view(x, y, True) for x, y in o]
    area = sum(p[0] * q[1] - q[0] * p[1] for p, q in zip(front, front[1:] + front[:1]))
    faces = [poly(back, '#DCD6C7', '#B9B4A5'), poly(front, '#F6F4EE', '#B9B4A5')
             + poly([view(WX + 7 * math.cos(t / 2), WY + 7 * math.sin(t / 2), False) for t in range(13)], '#B9B4A5', '#B9B4A5')]
    if area < 0:                             # 많이 열리면 뒷면이 보인다
        faces.reverse()
    side = sorted((min(front[i][2], front[i - 1][2]), i) for i in range(len(o)))
    return svg(300, 170, faces[0]
               + ''.join(poly([front[i - 1], front[i], back[i], back[i - 1]], '#CBC5B5', '#CBC5B5') for _, i in side)
               + faces[1])


# 연결 안 된 센서 표시
CROSS = '<path transform="translate(%d %d)" d="M-6 -6 L6 6 M6 -6 L-6 6" stroke="#F04438" stroke-width="4" stroke-linecap="round"/>'


# ---------- 센서 아래 바닥 ----------
def floor(fill):
    return svg(56, 40, '<rect x="1" y="1" width="54" height="38" rx="9" fill="%s" stroke="#C9D1DA" stroke-width="2"/>' % fill)


def spot(fill, mark=''):
    return svg(34, 40, '<rect x="1" y="1" width="32" height="38" rx="9" fill="%s" stroke="#C9D1DA" stroke-width="2"/>' % fill + mark)


FLOOR = [('0', floor('#FFFFFF'), 28, 20), ('1', floor('#15181C'), 28, 20), ('X', floor('#F3F4F6'), 28, 20)]
COLOR = [('0', spot('#E9EDF2'), 17, 20), ('1', spot('#F04438'), 17, 20),
         ('2', spot('#22B45F'), 17, 20), ('3', spot('#3C8FE8'), 17, 20),
         ('X', spot('#F3F4F6', CROSS % (17, 20)), 17, 20)]
# 숫자 모양: b0~b9 흰 바닥용, w0~w9 검은 바닥용, b- w- 빈칸
DIGITS = [(c + d, svg(10, 18, '' if d == '-' else text(5, 15, 16, d, col)), 5, 9)
          for c, col in (('b', INK), ('w', '#FFFFFF')) for d in '0123456789-'] + [(c + 'X', svg(20, 20, CROSS % (10, 10)), 10, 10) for c in 'bw']


# ---------- 오른쪽 ----------
def lamp(n):
    def c(y, on, a):
        return ('<circle cx="35" cy="%d" r="25" fill="%s" opacity="0.25"/>' % (y, a) if on else '') + \
               '<circle cx="35" cy="%d" r="19" fill="%s"/>' % (y, a if on else '#454B55')
    return svg(70, 126, '<rect x="5" y="2" width="60" height="122" rx="30" fill="#262A31"/>' + c(36, n == 1, '#FF4D42') + c(90, n == 2, '#34D27B')
               + (CROSS % (35, 63) if n == 'X' else ''))


def think(kind):
    a = 'fill="none" stroke="#2F6FED" stroke-width="9" stroke-linecap="round" stroke-linejoin="round"'
    pic, word, col = {
        '앞으로': ('<path d="M55 60 V14 M37 32 L55 13 L73 32" %s/>' % a, '앞으로', '#2F6FED'),
        # 앞에서 본 그림이라 로봇의 왼쪽은 화면 오른쪽
        '왼쪽': ('<path d="M31 60 V46 Q31 32 47 32 H80 M64 15 L82 32 L64 49" %s/>' % a, '왼쪽으로', '#2F6FED'),
        '오른쪽': ('<path d="M79 60 V46 Q79 32 63 32 H30 M46 15 L28 32 L46 49" %s/>' % a, '오른쪽으로', '#2F6FED'),
        '멈춤': ('<rect x="29" y="11" width="52" height="52" rx="14" fill="#F04438"/>', '멈춤', '#F04438'),
        '치우기': ('<rect x="29" y="11" width="52" height="52" rx="14" fill="#F59E0B"/><path d="M55 23 V41" stroke="#FFFFFF" stroke-width="8" stroke-linecap="round"/><circle cx="55" cy="52" r="4.5" fill="#FFFFFF"/>',
                '물건 치우기', '#C77700'),
        '확인': ('<rect x="29" y="11" width="52" height="52" rx="14" fill="#E9EDF2"/>' + CROSS % (55, 37), '센서 확인', '#F04438'),
    }[kind]
    return svg(110, 92, pic + text(55, 86, 15, word, col))


BACKDROP = svg(480, 360, '<rect width="480" height="360" fill="#F3F6F9"/><rect y="290" width="480" height="70" fill="#E4EAF0"/>'
               '<rect x="344" y="14" width="122" height="262" rx="18" fill="#FFFFFF"/>'
               '<rect x="364" y="158" width="82" height="2" rx="1" fill="#E4EAF0"/>')
DOT = svg(4, 4, '<rect width="4" height="4" fill="#FFFFFF" opacity="0.01"/>')


class Stage(me.Builder):
    """무대 스프라이트용 블록"""
    def block(self, spec, parent):
        k = spec[0]
        if k == 'value':
            bid = self.new(screen_ext.OPCODE, parent)
            self.blocks[bid]['inputs']['NAME'] = [1, [10, spec[1]]]
        elif k == 'setx':
            bid = self.new('motion_setx', parent)
            self.blocks[bid]['inputs']['X'] = self.operand(spec[1], bid)
        elif k in ('add', 'minus', 'times'):
            bid = self.new({'add': 'operator_add', 'minus': 'operator_subtract', 'times': 'operator_multiply'}[k], parent)
            self.blocks[bid]['inputs'].update(NUM1=self.operand(spec[1], bid), NUM2=self.operand(spec[2], bid))
        elif k == 'say':
            bid = self.new('looks_say', parent)
            self.blocks[bid]['inputs']['MESSAGE'] = self.operand(spec[1], bid)
        elif k == 'join':
            bid = self.new('operator_join', parent)
            self.blocks[bid]['inputs'].update(STRING1=self.operand(spec[1], bid), STRING2=self.operand(spec[2], bid))
        elif k == 'letter':
            bid = self.new('operator_letter_of', parent)
            self.blocks[bid]['inputs'].update(LETTER=self.operand(spec[1], bid), STRING=self.operand(spec[2], bid))
        elif k == 'length':
            bid = self.new('operator_length', parent)
            self.blocks[bid]['inputs']['STRING'] = self.operand(spec[1], bid)
        elif k == 'round':
            bid = self.new('operator_round', parent)
            self.blocks[bid]['inputs']['NUM'] = self.operand(spec[1], bid)
        elif k in ('show', 'hide'):
            bid = self.new('looks_' + k, parent)
        elif k == 'clone':
            bid = self.new('control_create_clone_of', parent)
            sh = self.new('control_create_clone_of_menu', bid)
            self.blocks[sh].update(shadow=True, fields={'CLONE_OPTION': ['_myself_', None]})
            self.blocks[bid]['inputs']['CLONE_OPTION'] = [1, sh]
        elif k == 'repeat':
            bid = self.new('control_repeat', parent)
            self.blocks[bid]['inputs'].update(TIMES=[1, [6, str(spec[1])]], SUBSTACK=[2, self.chain(spec[2], bid)])
        elif k == 'change':
            bid = self.new('data_changevariableby', parent)
            self.blocks[bid]['fields']['VARIABLE'] = [spec[1], self.var_id(spec[1])]
            self.blocks[bid]['inputs']['VALUE'] = [1, [4, str(spec[2])]]
        elif k == 'costume':
            bid = self.new('looks_switchcostumeto', parent)
            sh = self.new('looks_costume', bid)
            name = spec[1] if isinstance(spec[1], str) else '0'
            self.blocks[sh].update(shadow=True, fields={'COSTUME': [name, None]})
            self.blocks[bid]['inputs']['COSTUME'] = ([1, sh] if isinstance(spec[1], str)
                                                     else [3, self.block(spec[1], bid), sh])
        else:
            return super().block(spec, parent)
        return bid

    def hat(self, opcode, specs, y):
        top = self.new(opcode, None, top=True)
        self.blocks[top].update(x=60, y=y)
        self.blocks[top]['next'] = self.chain(specs, top)

    def on_start(self, specs, y):
        self.hat('event_whenbroadcastreceived', specs, y)
        top = [k for k, b in self.blocks.items() if b['opcode'] == 'event_whenbroadcastreceived'][-1]
        self.blocks[top]['fields']['BROADCAST_OPTION'] = [screen_ext.START, screen_ext.START_ID]

    def flag(self):
        """초록 깃발 → '로봇 화면' 신호 (스프라이트 하나에만 넣는다)"""
        top = self.new('event_whenflagclicked', None, top=True)
        bid = self.new('event_broadcast', top)
        self.blocks[top].update(x=400, y=60, next=bid)
        self.blocks[bid]['inputs']['BROADCAST_INPUT'] = [1, [11, screen_ext.START, screen_ext.START_ID]]

    def program(self, specs):
        if isinstance(specs, dict):
            self.on_start(specs['start'], 60)
            self.hat('control_start_as_clone', specs['clone'], 400)
        else:
            self.on_start(specs, 60)
        return self.blocks


def V(n):
    return ('value', n)


TICK = ('wait', 0.1)
NEAR = ('and', ('gt', V('CM'), 0), ('lt', V('CM'), 16))


def pick(*pairs, other):
    """조건을 차례로 보고 맞는 모양으로 바꾼다"""
    out = [('costume', other)]
    for cond, name in reversed(pairs):
        out = [('if_else', cond, [('costume', name)], out)]
    return out


ROBOT = [('forever', pick((('eq', V('C'), 1), '빨강'), (('eq', V('C'), 2), '초록'), (NEAR, '가까움'), other='보통') + [TICK])]
THINK = [('forever', pick((('eq', V('C'), 1), '멈춤'), (NEAR, '치우기'),
                          (('or', ('eq', V('L'), 'X'), ('eq', V('R'), 'X')), '확인'),
                          (('and', ('eq', V('L'), 1), ('eq', V('R'), 0)), '왼쪽'),
                          (('and', ('eq', V('R'), 1), ('eq', V('L'), 0)), '오른쪽'), other='앞으로') + [TICK])]
BUBBLE = [('forever', [('if_else', ('eq', V('CM'), 'X'), [('say', '거리 X')],
                        [('say', ('join', ('join', '거리 ', V('CM')), 'cm'))]), TICK])]
# 닫힘 = 1번 그림, 5도 열릴 때마다 다음 그림
WING = [('forever', [('costume', ('add', 1, ('round', ('times', V('A'), 1 / WING_STEP)))), ('wait', 0.03)])]


def follow(name):
    return [('forever', [('costume', V(name)), TICK])]


def digit(value, black, cx):
    """클론 하나 = 숫자 한 자리. 칸 가운데에 오도록 자릿수를 보고 옮긴다. (자리는 1~4)"""
    place = ('var', '자리')
    shape = lambda c: ('costume', ('join', c, ('letter', place, ('join', V(value), '----'))))
    return [('setx', ('add', cx - 240, ('times', 9.5, ('minus', place, ('times', 0.5, ('add', 1, ('length', V(value)))))))),
            ('if_else', ('eq', V(black), 1), [shape('w')], [shape('b')])]


def digits(value, black, cx):
    return dict(start=[('hide',), ('set', '자리', 1), ('repeat', 4, [('clone',), ('change', '자리', 1)])],
                clone=[('show',), ('forever', digit(value, black, cx) + [TICK])])


# (이름, 화면 x, 화면 y, 프로그램, 모양)
SPRITES = [
    ('로봇', 155, 150, ROBOT, [(n, robot(c), 139, 150) for n, c in
                             (('보통', '#8A93A0'), ('가까움', '#F59E0B'), ('빨강', '#FF4D42'), ('초록', '#34D27B'))]),
    ('날개', sx(WX), WY * K + OY, WING, [('열림%d' % a, wing(a), WCX, WCY) for a in range(0, WING_MAX + 1, WING_STEP)]),
    ('거리 말풍선', 232, 96, BUBBLE, [('점', DOT, 2, 2)]),
    ('오른쪽 바닥', RX - 8, FLOOR_Y, follow('R'), FLOOR),
    ('컬러 바닥', CX, FLOOR_Y, follow('C'), COLOR),
    ('왼쪽 바닥', LX + 8, FLOOR_Y, follow('L'), FLOOR),
    ('오른쪽 숫자', RX - 8, FLOOR_Y, digits('RV', 'R', RX - 8), DIGITS),
    ('왼쪽 숫자', LX + 8, FLOOR_Y, digits('LV', 'L', LX + 8), DIGITS),
    ('신호등', 405, 86, follow('C'), [(str(n), lamp(n), 35, 63) for n in (0, 1, 2, 3, 'X')]),
    ('로봇이 할 일', 405, 218, THINK, [(k, think(k), 55, 46) for k in ('앞으로', '왼쪽', '오른쪽', '멈춤', '치우기', '확인')]),
]


def make(filename, exts, program):
    with ZipFile(me.TEMPLATE) as z:
        files = {i.filename: z.read(i.filename) for i in z.infolist()}
    project, meta = json.loads(files['project.json']), json.loads(files['mscratch.json'])

    def costume(name, data, cx, cy):
        h = hashlib.md5(data).hexdigest()
        files[h + '.svg'] = data
        return {'name': name, 'bitmapResolution': 1, 'dataFormat': 'svg', 'assetId': h,
                'md5ext': h + '.svg', 'rotationCenterX': cx, 'rotationCenterY': cy}

    stage, base, uno = project['targets']
    stage['broadcasts'] = {screen_ext.START_ID: screen_ext.START}
    stage['costumes'] = [costume('backdrop1', BACKDROP, 240, 180)]
    state = next(k for k, v in meta['spritesState'].items() if v['name'] == 'Panda')
    base_state = meta['spritesState'].pop(state)
    new = []
    for i, (name, x, y, specs, cos) in enumerate(SPRITES):
        b = Stage()
        if i == 0:
            b.flag()
        t = json.loads(json.dumps(base))
        t.update(name=name, x=x - 240, y=180 - y, size=100, layerOrder=1 + i, currentCostume=0, sounds=[],
                 blocks=b.program(specs), costumes=[costume(*c) for c in cos], loadedExtIds=[screen_ext.EID])
        t['variables'] = {vid: [n, init] for n, (vid, init) in b.vars.items()}
        new.append(t)
        sid = 'zetinScreenSprite%d' % i
        meta['spritesState'][sid] = dict(base_state, id=sid, name=name)
        if name.endswith('숫자'):
            t['visible'] = False
    uno.update(layerOrder=len(new) + 1, loadedExtIds=exts,
               blocks=me.Builder().program(program))
    project['targets'] = [stage] + new + [uno]
    ext = meta['extensions']
    for k in [k for k in ext if k.startswith('ext_')]:
        del ext[k]
    for e in exts:
        ext[e] = {'isScratch': False, 'version': me.EXT_VERSION}
    ext[screen_ext.EID] = {'isScratch': False, 'version': me.EXT_VERSION}
    files['project.json'] = json.dumps(project, ensure_ascii=False).encode()
    files['mscratch.json'] = json.dumps(meta, ensure_ascii=False).encode()
    out = me.OUTDIR / (filename + '.mblock')
    out.parent.mkdir(parents=True, exist_ok=True)
    with ZipFile(out, 'w', ZIP_DEFLATED) as z:
        for name, data in files.items():
            z.writestr(name, data)
    print('만듦:', out.name)


def main():
    for name, (exts, specs) in me.EXAMPLES.items():
        if specs[0] == me.SCREEN:
            make(name, exts, specs)


if __name__ == '__main__':
    main()
