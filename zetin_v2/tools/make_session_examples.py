#!/usr/bin/env python3
"""회차별 mBlock 예제 만들기 (sessions/2회차, 3회차, 4회차 폴더).

교안의 블록 조립 예시를 그대로 옮긴다. 회차 확장(build_sessions.py)을 쓴다.
  2회차 예제: ZETIN 2회차 선
  3회차 예제: ZETIN 2회차 선 + ZETIN 3회차 장애물
  4회차 예제: 2·3·4회차 확장 셋 다

사용 (zetin_v2 폴더에서):  python tools/make_session_examples.py
"""
import json
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED

import build_sessions as bs

V2 = Path(__file__).resolve().parents[1]
TEMPLATE = V2 / 'tools' / 'template_project.mblock'
OUTDIR = V2 / 'sessions'
EXT_VERSION = bs.bm.VERSION

OWNER = {}  # opcode → 확장 id (zr_print는 가장 늦은 회차 것이 아니라 예제마다 정한다)
for s in bs.SESSIONS:
    for op in s['opcodes']:
        if op != 'zr_print':
            OWNER[op] = s['eid']
S2, S3, S4 = (s['eid'] for s in bs.SESSIONS)


class Builder:
    def __init__(self, exts):
        self.blocks, self.vars, self.n = {}, {}, 0
        self.print_ext = exts[-1]

    def nid(self):
        self.n += 1
        return 'zs%04d' % self.n

    def var_id(self, name, init=0):
        if name not in self.vars:
            self.vars[name] = ('zv%02d' % (len(self.vars) + 1), init)
        return self.vars[name][0]

    def new(self, opcode, parent, top=False):
        bid = self.nid()
        self.blocks[bid] = {'opcode': opcode, 'next': None, 'parent': parent, 'inputs': {},
                            'fields': {}, 'shadow': False, 'topLevel': top}
        return bid

    def operand(self, v, parent):
        """숫자 칸에 들어갈 값: 숫자/문자, ('var', 이름), 또는 값 블록"""
        if isinstance(v, (int, float, str)):
            return [1, [10, str(v)]]
        if v[0] == 'var':
            return [3, [12, v[1], self.var_id(v[1])], [10, '']]
        return [3, self.block(v, parent), [10, '']]

    def block(self, spec, parent):
        kind = spec[0]
        if kind == 'forever':
            bid = self.new('control_forever', parent)
            first = self.chain(spec[1], bid)
            if first:
                self.blocks[bid]['inputs']['SUBSTACK'] = [2, first]
        elif kind in ('if', 'if_else'):
            bid = self.new('control_' + kind, parent)
            b = self.blocks[bid]
            b['inputs']['CONDITION'] = [2, self.block(spec[1], bid)]
            t = self.chain(spec[2], bid)
            if t:
                b['inputs']['SUBSTACK'] = [2, t]
            if kind == 'if_else':
                e = self.chain(spec[3], bid)
                if e:
                    b['inputs']['SUBSTACK2'] = [2, e]
        elif kind == 'wait':
            bid = self.new('control_wait', parent)
            self.blocks[bid]['inputs']['DURATION'] = [1, [5, str(spec[1])]]
        elif kind == 'set':
            bid = self.new('data_setvariableto', parent)
            b = self.blocks[bid]
            b['fields']['VARIABLE'] = [spec[1], self.var_id(spec[1])]
            b['inputs']['VALUE'] = self.operand(spec[2], bid)
        elif kind in ('gt', 'lt', 'eq'):
            bid = self.new({'gt': 'operator_gt', 'lt': 'operator_lt', 'eq': 'operator_equals'}[kind], parent)
            b = self.blocks[bid]
            b['inputs']['OPERAND1'] = self.operand(spec[1], bid)
            b['inputs']['OPERAND2'] = self.operand(spec[2], bid)
        elif kind in ('and', 'or'):
            bid = self.new('operator_' + kind, parent)
            b = self.blocks[bid]
            b['inputs']['OPERAND1'] = [2, self.block(spec[1], bid)]
            b['inputs']['OPERAND2'] = [2, self.block(spec[2], bid)]
        else:
            op = spec[0]
            inputs = spec[1] if len(spec) > 1 else {}
            fields = spec[2] if len(spec) > 2 else {}
            ext = self.print_ext if op == 'zr_print' else OWNER[op]
            bid = self.new(ext + '.' + op, parent)
            b = self.blocks[bid]
            for k, v in inputs.items():
                b['inputs'][k] = [1, [4, str(v)]]
            for k, v in fields.items():
                b['fields'][k] = [str(v), None]
        return bid

    def chain(self, specs, parent):
        first = prev = None
        for spec in specs:
            bid = self.block(spec, prev or parent)
            if prev:
                self.blocks[prev]['next'] = bid
            else:
                first = bid
            prev = bid
        return first

    def program(self, specs):
        top = self.nid()
        self.blocks[top] = {'opcode': 'arduino_uno.arduino_when_board_launch', 'next': None,
                            'parent': None, 'inputs': {}, 'fields': {}, 'shadow': False,
                            'topLevel': True, 'x': 60, 'y': 60}
        self.blocks[top]['next'] = self.chain(specs, top)
        return self.blocks


# ---------- 자주 쓰는 조각 ----------
LEFT, RIGHT = 0, 1
FWD = 0


def wheels(l, r):
    """왼쪽 바퀴 앞으로 l %, 오른쪽 바퀴 앞으로 r % (교안의 '왼쪽/오른쪽 모터' 블록)"""
    return [('zr_wheel', {'PCT': l}, {'SIDE': LEFT, 'DIR': FWD}),
            ('zr_wheel', {'PCT': r}, {'SIDE': RIGHT, 'DIR': FWD})]


SETUP = [('zr_set_wheels', {}, {'SWAP': 0, 'INVL': 0, 'INVR': 0}),
         ('zr_set_trim', {'L': 100, 'R': 100})]
LINE_SETUP = SETUP + [('zr_set_line_lr', {'L': 90, 'R': 90}),
                      ('zr_set_line_speed', {'GO': 30, 'TURN': 10})]
START = ('zr_wait_start', {'SEC': 3}, {'MODE': 0})
FOLLOW = ('zr_follow_line',)

# 2회차 교안 4.6: 두 IR 값과 기준값 비교 (가운데 방식: 둘 다 검정이면 직진)
L_BLACK = ('gt', ('zr_ir_value', {}, {'SIDE': LEFT}), ('var', '왼쪽기준값'))
R_BLACK = ('gt', ('zr_ir_value', {}, {'SIDE': RIGHT}), ('var', '오른쪽기준값'))
MY_LINE = ('if_else', ('and', L_BLACK, R_BLACK), wheels(35, 35),
           [('if_else', L_BLACK, wheels(15, 35),
             [('if_else', R_BLACK, wheels(35, 15), [('zr_stop',)])])])
MY_LINE_SETUP = [('set', '왼쪽기준값', 90), ('set', '오른쪽기준값', 90)]

ARM_SETUP = [('zr_set_arm', {'HOME': 90, 'SWEEP': 170}), ('zr_set_arm_speed', {'MS': 10})]

EXAMPLES = {
    # ===================== 2회차 =====================
    '2회차/2-1_바퀴확인_멘토': ([S2], SETUP + [('forever', [
        ('zr_wheel', {'PCT': 40}, {'SIDE': LEFT, 'DIR': FWD}), ('wait', 2), ('zr_stop',), ('wait', 1),
        ('zr_wheel', {'PCT': 40}, {'SIDE': RIGHT, 'DIR': FWD}), ('wait', 2), ('zr_stop',), ('wait', 1),
        ('zr_drive', {'PCT': 30}, {'DIR': 0}), ('wait', 3), ('zr_stop',), ('wait', 2)])]),
    # 교안 4.1 기본 예제: 정지 → 3초 → 좌우 35% → 1초 → 정지
    '2회차/2-2_처음_움직이기': ([S2], SETUP + [('zr_stop',), ('wait', 3)] + wheels(35, 35)
                              + [('wait', 1), ('zr_stop',)]),
    # 교안 4.3: 흰/검은 카드 위 IR 숫자 관찰 (시리얼 모니터)
    '2회차/2-3_IR값_보기': ([S2], [('forever', [('zr_print',)])]),
    # 교안 4.6 라인트레이싱 프로그램 (변수 + 조건문)
    '2회차/2-4_선따라가기_내가_만들기': ([S2], SETUP + MY_LINE_SETUP
                                    + [('zr_stop',), ('wait', 3), ('forever', [MY_LINE])]),
    # 추가 지원: 한 블록 (⚙ 기준 숫자·빠르기만 바꾼다)
    '2회차/2-5_선따라가기_한_블록': ([S2], LINE_SETUP + [START, ('forever', [FOLLOW])]),
    # 도전 활동
    '2회차/2-6_도전_부드럽게_따라가기': ([S2], SETUP + [
        ('zr_set_ir_range', {'WL': 22, 'BL': 150, 'WR': 22, 'BR': 270}),
        ('zr_set_smooth', {'BASE': 30, 'GAIN': 20}), START, ('forever', [('zr_follow_smooth',)])]),

    # ===================== 3회차 =====================
    # 교안 4.2: 10/20/30cm 거리 관찰
    '3회차/3-1_거리_보기': ([S2, S3], [('forever', [('zr_print',)])]),
    # 교안 4.3: 거리값 < 정지 기준이면 정지, 아니면 선 따라가기
    '3회차/3-2_장애물에서_멈추기': ([S2, S3], LINE_SETUP + [('set', '정지기준', 15), START, ('forever', [
        ('if_else', ('lt', ('zr_distance',), ('var', '정지기준')), [('zr_stop',)], [FOLLOW])])]),
    # 방식 A 밀개: 정지 → 밀기 → 다시 선 따라가기
    '3회차/3-3_대응A_밀개': ([S2, S3], LINE_SETUP + [START, ('forever', [
        ('if_else', ('zr_obstacle', {'CM': 15}),
         [('zr_stop',), ('wait', 0.5), ('zr_push', {'SEC': 1}), ('wait', 0.5)], [FOLLOW])])]),
    # 방식 B 서보 팔: 정지 → 팔로 치우기 → 물건이 멀어질 때까지 기다리기
    '3회차/3-4_대응B_서보팔': ([S2, S3], LINE_SETUP + ARM_SETUP + [START, ('forever', [
        ('if_else', ('zr_obstacle', {'CM': 15}),
         [('zr_stop',), ('zr_arm_sweep',), ('zr_wait_clear', {'CM': 20, 'SEC': 5})], [FOLLOW])])]),
    # 방식 C 우회: 옆으로 돌아서 지나간 뒤 선을 다시 찾는다
    '3회차/3-5_대응C_피해가기': ([S2, S3], LINE_SETUP + [
        ('zr_set_detour', {'TURN': 0.4, 'SIDE': 0.8, 'PASS': 1.2}),
        ('zr_set_obstacle_speed', {'SPIN': 45, 'GO': 30}), START, ('forever', [
            ('if_else', ('zr_obstacle', {'CM': 15}), [('zr_detour', {}, {'DIR': 1})], [FOLLOW])])]),

    # ===================== 4회차 =====================
    # 교안 4.3: 빨강·초록 카드 판별 관찰
    '4회차/4-1_색_보기': ([S2, S3, S4], [('forever', [('zr_print',)])]),
    # 교안 4.4 그림 4: 신호대기 변수
    '4회차/4-2_신호등_신호대기': ([S2, S3, S4], LINE_SETUP + [('zr_stop',), ('set', '신호대기', 0), START,
        ('forever', [
            ('if_else', ('zr_light_is', {}, {'LIGHT': 1}), [('set', '신호대기', 1)],
             [('if', ('zr_light_is', {}, {'LIGHT': 2}), [('set', '신호대기', 0)])]),
            ('if_else', ('eq', ('var', '신호대기'), 1), [('zr_stop',)], [FOLLOW])])]),
    # 교안 4.6 그림 6: 신호 → 장애물 → 선 순서 (서보 팔 방식)
    '4회차/4-3_전체미션': ([S2, S3, S4], LINE_SETUP + ARM_SETUP + [('zr_stop',), ('set', '신호대기', 0),
        START, ('forever', [
            ('if_else', ('zr_light_is', {}, {'LIGHT': 1}), [('set', '신호대기', 1)],
             [('if', ('zr_light_is', {}, {'LIGHT': 2}), [('set', '신호대기', 0)])]),
            ('if_else', ('eq', ('var', '신호대기'), 1), [('zr_stop',)],
             [('if_else', ('zr_obstacle', {'CM': 15}),
               [('zr_stop',), ('zr_arm_sweep',), ('zr_wait_clear', {'CM': 20, 'SEC': 5})],
               [FOLLOW])])])]),
    # 추가 지원: 변수 없이 '빨간 불이면 기다리기' 한 블록
    '4회차/4-4_전체미션_간단': ([S2, S3, S4], LINE_SETUP + ARM_SETUP + [START, ('forever', [
        ('zr_wait_red', {'SEC': 20}),
        ('if_else', ('zr_obstacle', {'CM': 15}),
         [('zr_stop',), ('zr_arm_sweep',), ('zr_wait_clear', {'CM': 20, 'SEC': 5})], [FOLLOW])])]),
}


def main():
    with ZipFile(TEMPLATE) as z:
        files = {i.filename: z.read(i.filename) for i in z.infolist()}
        infos = z.infolist()
    for name, (exts, specs) in EXAMPLES.items():
        project = json.loads(files['project.json'])
        meta = json.loads(files['mscratch.json'])
        target = next(t for t in project['targets'] if t['name'] == 'arduino_uno')
        b = Builder(exts)
        target['blocks'] = b.program(specs)
        target['variables'] = {vid: [vname, init] for vname, (vid, init) in b.vars.items()}
        used = {bl['opcode'].split('.')[0] for bl in target['blocks'].values()}
        missing = used & {s['eid'] for s in bs.SESSIONS} - set(exts)
        if missing:
            raise SystemExit(name + ': 확장 목록에 없는 블록 ' + str(missing))
        target['loadedExtIds'] = list(exts)
        ext_meta = meta['extensions']
        for k in [k for k in ext_meta if k.startswith('ext_')]:
            del ext_meta[k]
        for e in exts:
            ext_meta[e] = {'isScratch': False, 'version': EXT_VERSION}
        out = OUTDIR / (name + '.mblock')
        out.parent.mkdir(parents=True, exist_ok=True)
        with ZipFile(out, 'w', ZIP_DEFLATED) as z:
            for i in infos:
                data = files[i.filename]
                if i.filename == 'project.json':
                    data = json.dumps(project, ensure_ascii=False).encode()
                elif i.filename == 'mscratch.json':
                    data = json.dumps(meta, ensure_ascii=False).encode()
                z.writestr(i.filename, data)
        print('만듦:', name + '.mblock', '블록', len(target['blocks']), '개, 변수', len(b.vars), '개')


if __name__ == '__main__':
    main()
