#!/usr/bin/env python3
"""판다 화면 예제 만들기 (sessions/멘토/0-4_판다_화면으로_센서_보기.mblock).

UNO가 보낸 센서 값을 mBlock 무대에 그림으로 보여 준다.
  장치: ⚙ 판다 화면으로 센서 값 보내기 (ZETIN 멘토) + 업로드 모드 방송
  무대: 바닥 센서 동그라미 2개, 신호등, 가까울수록 커지는 판다

사용 (zetin_v2 폴더에서):  python tools/make_panda_example.py
"""
import hashlib
import json
from zipfile import ZipFile, ZIP_DEFLATED

import make_session_examples as me

OUT = me.OUTDIR / '멘토' / '0-4_판다_화면으로_센서_보기.mblock'
FONT = 'font-family="Sans Serif" text-anchor="middle"'


def svg(w, h, body):
    return ('<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d">%s</svg>'
            % (w, h, w, h, body)).encode()


def floor(fill, ink, word):
    return svg(110, 110, '<circle cx="55" cy="55" r="50" fill="%s" stroke="#5B616D" stroke-width="6"/>'
               '<text x="55" y="63" font-size="24" fill="%s" %s>%s</text>' % (fill, ink, FONT, word))


def lamp(red, green, blue):
    c = '<circle cx="45" cy="%d" r="24" fill="%s"/>'
    return svg(90, 190, '<rect x="5" y="5" width="80" height="180" rx="22" fill="#3A3F48"/>'
               + c % (38, '#F0453F' if red else '#6E5658') + c % (95, '#3C9BF0' if blue else '#566270')
               + c % (152, '#35C26B' if green else '#566E60'))


BACKDROP = svg(480, 360,
    '<rect width="480" height="360" fill="#EAF6FF"/><rect y="195" width="480" height="165" fill="#D6E9D8"/>'
    '<text x="75" y="348" font-size="18" fill="#33404D" {0}>왼쪽 바닥</text>'
    '<text x="215" y="348" font-size="18" fill="#33404D" {0}>오른쪽 바닥</text>'
    '<text x="400" y="110" font-size="18" fill="#33404D" {0}>신호등</text>'.format(FONT))


class Stage(me.Builder):
    """무대 스프라이트용 블록"""
    def value(self, name):
        return ('value', name)

    def block(self, spec, parent):
        k = spec[0]
        if k == 'value':
            bid = self.new('sprite_broadcast.BLOCK_1546415356012', parent)
            self.blocks[bid]['inputs']['MESSAGE'] = [1, [10, spec[1]]]
        elif k == 'say':
            bid = self.new('looks_say', parent)
            self.blocks[bid]['inputs']['MESSAGE'] = self.operand(spec[1], bid)
        elif k == 'size':
            bid = self.new('looks_setsizeto', parent)
            self.blocks[bid]['inputs']['SIZE'] = self.operand(spec[1], bid)
        elif k == 'join':
            bid = self.new('operator_join', parent)
            self.blocks[bid]['inputs'].update(STRING1=self.operand(spec[1], bid), STRING2=self.operand(spec[2], bid))
        elif k == 'minus':
            bid = self.new('operator_subtract', parent)
            self.blocks[bid]['inputs'].update(NUM1=self.operand(spec[1], bid), NUM2=self.operand(spec[2], bid))
        elif k == 'costume':
            bid = self.new('looks_switchcostumeto', parent)
            sh = self.new('looks_costume', bid)
            self.blocks[sh].update(shadow=True, fields={'COSTUME': ['0', None]})
            self.blocks[bid]['inputs']['COSTUME'] = [3, self.block(spec[1], bid), sh]
        else:
            return super().block(spec, parent)
        return bid

    def program(self, specs):
        top = self.new('event_whenflagclicked', None, top=True)
        self.blocks[top].update(x=60, y=60)
        self.blocks[top]['next'] = self.chain(specs, top)
        return self.blocks


V = lambda n: ('value', n)
PANDA = [('forever', [
    ('size', ('minus', 170, V('CM'))),
    ('if_else', ('eq', V('C'), 1), [('say', '빨간 불! 멈춰!')], [
        ('if_else', ('eq', V('C'), 2), [('say', '초록 불! 출발!')], [
            ('if_else', ('lt', V('CM'), 100),
             [('say', ('join', ('join', '앞에 물건! ', V('CM')), ' cm'))],
             [('say', '앞에 아무것도 없어')])])]),
    ('wait', 0.1)])]


def circle(flag, number):
    return [('forever', [('costume', V(flag)), ('say', V(number)), ('wait', 0.1)])]


def main():
    with ZipFile(me.TEMPLATE) as z:
        files = {i.filename: z.read(i.filename) for i in z.infolist()}
    project, meta = json.loads(files['project.json']), json.loads(files['mscratch.json'])

    def costume(name, data, cx, cy):
        h = hashlib.md5(data).hexdigest()
        files[h + '.svg'] = data
        return {'name': name, 'bitmapResolution': 1, 'dataFormat': 'svg', 'assetId': h,
                'md5ext': h + '.svg', 'rotationCenterX': cx, 'rotationCenterY': cy}

    stage, panda, uno = project['targets']
    stage['costumes'] = [costume('backdrop1', BACKDROP, 240, 180)]
    panda.update(x=-95, y=85, size=70, blocks=Stage().program(PANDA), loadedExtIds=['sprite_broadcast'])
    white, black = floor('#FFFFFF', '#33404D', '흰색'), floor('#15181C', '#FFFFFF', '검은색')
    new = []
    for i, (name, x, y, specs, cos) in enumerate([
            ('왼쪽 바닥', -165, -98, circle('L', 'LV'), [('0', white, 55, 55), ('1', black, 55, 55)]),
            ('오른쪽 바닥', -25, -98, circle('R', 'RV'), [('0', white, 55, 55), ('1', black, 55, 55)]),
            ('신호등', 160, -40, [('forever', [('costume', V('C')), ('wait', 0.1)])],
             [('0', lamp(0, 0, 0), 45, 95), ('1', lamp(1, 0, 0), 45, 95),
              ('2', lamp(0, 1, 0), 45, 95), ('3', lamp(0, 0, 1), 45, 95)])]):
        t = json.loads(json.dumps(panda))
        t.update(name=name, x=x, y=y, size=100, layerOrder=2 + i, currentCostume=0, sounds=[],
                 blocks=Stage().program(specs), costumes=[costume(*c) for c in cos])
        new.append(t)
    uno.update(layerOrder=5, loadedExtIds=[me.SM, 'arduino_broadcast'],
               blocks=me.Builder().program([('forever', [('zm_panda',)])]))
    project['targets'] = [stage, panda] + new + [uno]
    base = next(v for v in meta['spritesState'].values() if v['name'] == 'Panda')
    for i, t in enumerate(new):
        sid = 'zetinPandaSprite%d' % i
        meta['spritesState'][sid] = dict(base, id=sid, name=t['name'])
    ext = meta['extensions']
    for k in [k for k in ext if k.startswith('ext_')]:
        del ext[k]
    ext[me.SM] = {'isScratch': False, 'version': me.EXT_VERSION}
    ext['arduino_broadcast'] = {'isScratch': False, 'version': '0.1.12'}
    ext['sprite_broadcast'] = {'isScratch': False, 'version': '0.0.8'}
    files['project.json'] = json.dumps(project, ensure_ascii=False).encode()
    files['mscratch.json'] = json.dumps(meta, ensure_ascii=False).encode()
    OUT.parent.mkdir(parents=True, exist_ok=True)
    with ZipFile(OUT, 'w', ZIP_DEFLATED) as z:
        for name, data in files.items():
            z.writestr(name, data)
    print('만듦:', OUT.name)


if __name__ == '__main__':
    main()
