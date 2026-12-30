#!/usr/bin/env python3
"""수업용 mBlock 예제 만들기 (sessions/멘토, 2회차, 3회차, 4회차 폴더).

학생 예제에는 ⚙ 블록이 없다. 멘토가 0-1로 맞춘 값이 로봇에 저장되어 있다.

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

OWNER = {op: s['eid'] for s in bs.SESSIONS for op in s['opcodes']}  # opcode → 확장 id
S2, S3, S4, SM = (s['eid'] for s in bs.SESSIONS)


class Builder:
    def __init__(self):
        self.blocks, self.vars, self.n = {}, {}, 0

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
            ext = OWNER[op]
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
        """묶음 하나(블록 목록) 또는 여러 개([묶음, 묶음]). 묶음마다 '시작될 때' 모자를 씌운다."""
        stacks = specs if isinstance(specs[0], list) else [specs]
        for i, stack in enumerate(stacks):
            self.stack(stack, 60 + 130 * i)
        return self.blocks

    def stack(self, specs, y):
        top = self.nid()
        self.blocks[top] = {'opcode': 'arduino_uno.arduino_when_board_launch', 'next': None,
                            'parent': None, 'inputs': {}, 'fields': {}, 'shadow': False,
                            'topLevel': True, 'x': 60, 'y': y}
        self.blocks[top]['next'] = self.chain(specs, top)


LEFT, RIGHT = 0, 1
FWD, BACK, TO_LEFT, TO_RIGHT = 0, 1, 2, 3
PUSH, ARM, DETOUR = 0, 1, 2
RED, GREEN = 1, 2

START = ('ze_start',)
STOP = ('ze_stop',)
FOLLOW = ('ze_follow',)
NEAR = ('ze_near', {'CM': 15})


def go(d, pct=30):
    return ('ze_go', {'PCT': pct}, {'DIR': d})


def black(side):
    return ('ze_black', {}, {'SIDE': side})


def clear(way):
    return ('ze_clear', {}, {'WAY': way})


def light(c):
    return ('ze_light', {}, {'LIGHT': c})


SETTINGS = [('zm_trim', {'L': 100, 'R': 100}), ('zm_line', {'L': 90, 'R': 90}),
            ('zm_speed', {'GO': 30, 'TURN': 10}), ('zm_arm', {'HOME': 90, 'SWEEP': 0}),
            ('zm_detour', {'TURN': 0.4, 'SIDE': 0.8, 'PASS': 1.2}), ('zm_color', {'R': 45, 'G': 42})]
RED_WAIT = ('if', light(RED), [('ze_wait_green',)])

# 로봇 화면 묶음: 본 프로그램과 따로 놓는다
SCREEN = [('ze_screen',)]

EXAMPLES = {
    '멘토/0-1_로봇_맞추고_저장하기': ([SM], SETTINGS + [('forever', [('zm_print',)])]),
    '멘토/0-2_센서_값_보기': ([SM], [('forever', [('zm_print',)])]),
    '멘토/0-3_직진_확인': ([S2, SM], [SCREEN, [('zm_trim', {'L': 100, 'R': 100}), START, go(FWD), ('wait', 3), STOP]]),
    '멘토/0-4_로봇_화면으로_센서_보기': ([S2], [SCREEN]),
    '로봇화면 백지예제': ([S2, S3, S4], [SCREEN]),
    '멘토/0-5_로봇_화면으로_팔_보기': ([S2, S3], [SCREEN, [('forever', [('if', NEAR, [clear(ARM)])])]]),

    '2회차/2-1_처음_움직이기': ([S2], [SCREEN, [('forever', [START, go(FWD), ('wait', 1), STOP])]]),
    '2회차/2-2_선_따라가기_만들기': ([S2], [SCREEN, [START, ('forever', [
        ('if_else', black(LEFT), [go(TO_LEFT)],
         [('if_else', black(RIGHT), [go(TO_RIGHT)], [go(FWD)])])])]]),
    '2회차/2-3_선_따라가기_한_블록(저학년)': ([S2], [SCREEN, [START, ('forever', [FOLLOW])]]),

    '3회차/3-1_물건_앞에서_멈추기': ([S2, S3], [SCREEN, [START, ('forever', [
        ('if_else', NEAR, [STOP], [FOLLOW])])]]),
    '3회차/3-2_물건_치우기': ([S2, S3], [SCREEN, [START, ('forever', [
        ('if_else', NEAR, [clear(ARM)], [FOLLOW])])]]),

    '4회차/4-1_신호등_지키기': ([S2, S3, S4], [SCREEN, [START, ('forever', [RED_WAIT, FOLLOW])]]),
    '4회차/4-2_전체_미션': ([S2, S3, S4], [SCREEN, [START, ('forever', [
        RED_WAIT, ('if_else', NEAR, [clear(ARM)], [FOLLOW])])]]),
}


def main():
    with ZipFile(TEMPLATE) as z:
        files = {i.filename: z.read(i.filename) for i in z.infolist()}
        infos = z.infolist()
    for name, (exts, specs) in EXAMPLES.items():
        if specs[0] == SCREEN:   # 로봇 화면이 있는 예제는 make_screen_example.py가 만든다
            continue
        project = json.loads(files['project.json'])
        meta = json.loads(files['mscratch.json'])
        target = next(t for t in project['targets'] if t['name'] == 'arduino_uno')
        b = Builder()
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
