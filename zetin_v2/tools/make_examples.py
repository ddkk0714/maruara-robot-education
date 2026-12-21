#!/usr/bin/env python3
"""ZETIN 로봇 v2 mBlock 예제(.mblock) 만들기.

tools/template_project.mblock(mBlock 5.6.0이 저장한 Arduino Uno 프로젝트)을 틀로 쓰고
블록만 새로 넣는다. 확장은 ZETIN 로봇(ext_zetin_robot) 하나만 쓴다.

사용 (zetin_v2 폴더에서):  python tools/make_examples.py
"""
import json
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED

V2 = Path(__file__).resolve().parents[1]
TEMPLATE = V2 / 'tools' / 'template_project.mblock'
OUTDIR = V2 / 'mblock'
EXT = 'ext_zetin_robot'
EXT_VERSION = '2.1.1'


class Builder:
    def __init__(self):
        self.blocks = {}
        self.n = 0

    def nid(self):
        self.n += 1
        return 'zr%04d' % self.n

    def block(self, spec, parent):
        """spec = (opcode, {입력}, {필드}) 또는 ('if_else', cond, [then], [else]) 등"""
        kind = spec[0]
        bid = self.nid()
        b = {'opcode': None, 'next': None, 'parent': parent, 'inputs': {}, 'fields': {},
             'shadow': False, 'topLevel': False}
        self.blocks[bid] = b
        if kind == 'forever':
            b['opcode'] = 'control_forever'
            first = self.chain(spec[1], bid)
            if first:
                b['inputs']['SUBSTACK'] = [2, first]
        elif kind == 'if_else':
            b['opcode'] = 'control_if_else'
            b['inputs']['CONDITION'] = [2, self.block(spec[1], bid)]
            t = self.chain(spec[2], bid)
            e = self.chain(spec[3], bid)
            if t:
                b['inputs']['SUBSTACK'] = [2, t]
            if e:
                b['inputs']['SUBSTACK2'] = [2, e]
        elif kind == 'if':
            b['opcode'] = 'control_if'
            b['inputs']['CONDITION'] = [2, self.block(spec[1], bid)]
            t = self.chain(spec[2], bid)
            if t:
                b['inputs']['SUBSTACK'] = [2, t]
        elif kind == 'wait':
            b['opcode'] = 'control_wait'
            b['inputs']['DURATION'] = [1, [5, str(spec[1])]]
        else:
            op, inputs, fields = spec[0], spec[1] if len(spec) > 1 else {}, spec[2] if len(spec) > 2 else {}
            b['opcode'] = EXT + '.' + op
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
        first = self.chain(specs, top)
        self.blocks[top]['next'] = first
        return self.blocks


def settings(arm=False):
    s = [('zr_set_wheels', {}, {'SWAP': 0, 'INVL': 0, 'INVR': 0}),
         ('zr_set_trim', {'L': 100, 'R': 100}),
         ('zr_set_line', {'VAL': 90}),
         ('zr_set_line_speed', {'GO': 30, 'TURN': 10})]
    if arm:
        s.append(('zr_set_arm', {'HOME': 90, 'SWEEP': 170}))
    return s


START = ('zr_wait_start', {'SEC': 3}, {'MODE': 0})
FOLLOW = ('zr_follow_line',)
OBSTACLE = ('if_else', ('zr_obstacle', {'CM': 15}),
            [('zr_arm_sweep',), ('zr_wait_clear', {'CM': 20, 'SEC': 5})],
            [FOLLOW])

EXAMPLES = {
    '01_바퀴확인': [
        ('zr_set_wheels', {}, {'SWAP': 0, 'INVL': 0, 'INVR': 0}),
        ('zr_set_trim', {'L': 100, 'R': 100}),
        ('forever', [
            ('zr_wheel', {'PCT': 40}, {'SIDE': 0, 'DIR': 0}), ('wait', 2),
            ('zr_stop',), ('wait', 1),
            ('zr_wheel', {'PCT': 40}, {'SIDE': 1, 'DIR': 0}), ('wait', 2),
            ('zr_stop',), ('wait', 1),
            ('zr_drive', {'PCT': 30}, {'DIR': 0}), ('wait', 3),
            ('zr_stop',), ('wait', 2),
        ])],
    '02_센서값보기': [
        ('forever', [('zr_print',)])],
    '03_선따라가기_조건문': settings() + [START, ('forever', [
        ('if_else', ('zr_sees_line', {}, {'SIDE': 0}),
         [('zr_move', {}, {'MOVE': 1})],
         [('if_else', ('zr_sees_line', {}, {'SIDE': 1}),
           [('zr_move', {}, {'MOVE': 2})],
           [('zr_move', {}, {'MOVE': 0})])])])],
    '04_선따라가기_한블록': settings() + [START, ('forever', [FOLLOW])],
    '08_부드럽게_선따라가기': [
        ('zr_set_wheels', {}, {'SWAP': 0, 'INVL': 0, 'INVR': 0}),
        ('zr_set_trim', {'L': 100, 'R': 100}),
        ('zr_set_ir_range', {'WL': 22, 'BL': 150, 'WR': 22, 'BR': 270}),
        ('zr_set_smooth', {'BASE': 30, 'GAIN': 20}),
        START, ('forever', [('zr_follow_smooth',)])],
    '05_장애물': settings(arm=True) + [START, ('forever', [OBSTACLE])],
    '06_신호등': settings() + [START, ('forever', [('zr_wait_red', {'SEC': 20}), FOLLOW])],
    '07_전체미션': settings(arm=True) + [START, ('forever', [('zr_wait_red', {'SEC': 20}), OBSTACLE])],
}


def main():
    OUTDIR.mkdir(exist_ok=True)
    with ZipFile(TEMPLATE) as z:
        files = {i.filename: z.read(i.filename) for i in z.infolist()}
        infos = z.infolist()
    for name, specs in EXAMPLES.items():
        project = json.loads(files['project.json'])
        meta = json.loads(files['mscratch.json'])
        target = next(t for t in project['targets'] if t['name'] == 'arduino_uno')
        target['blocks'] = Builder().program(specs)
        target['loadedExtIds'] = [EXT]
        exts = meta['extensions']
        for k in [k for k in exts if k.startswith('ext_')]:
            del exts[k]
        exts[EXT] = {'isScratch': False, 'version': EXT_VERSION}
        out = OUTDIR / (name + '.mblock')
        with ZipFile(out, 'w', ZIP_DEFLATED) as z:
            for i in infos:
                data = files[i.filename]
                if i.filename == 'project.json':
                    data = json.dumps(project, ensure_ascii=False).encode()
                elif i.filename == 'mscratch.json':
                    data = json.dumps(meta, ensure_ascii=False).encode()
                z.writestr(i.filename, data)
        print('만듦:', out.name, '블록', len(target['blocks']), '개')


if __name__ == '__main__':
    main()
