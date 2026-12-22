#!/usr/bin/env python3
"""수업용 mBlock 확장 5개 만들기 (학생용 회차별 3개 + 로봇 화면 1개 + 멘토용 1개).

학생용 블록은 10개, 멘토용(⚙) 블록은 7개다. 블록 정의는 build_mext.py의 EASY_SPECS에 있다.
  - 학생: ZETIN 2회차 선(6) / 3회차 장애물(2) / 4회차 신호등(2). 회차마다 하나씩 더 추가해 쓴다.
  - 멘토: ZETIN 멘토(7). ⚙ 값은 로봇(EEPROM)에 저장되므로 학생 프로그램에는 필요 없다.
  - 네 확장 모두 같은 ZetinRobot.h를 넣는다. 반드시 같이 다시 만든다.

사용 (zetin_v2 폴더에서):  python tools/build_sessions.py   → sessions/*.mext
"""
from pathlib import Path
import build_mext as bm
import screen_ext

OUTDIR = bm.V2 / 'sessions'

SESSIONS = [
    dict(file='ZETIN_2회차_선.mext', eid='ext_zetin_s2', cat='cate_zetin_s2',
         name='ZETIN 2회차 선', cls='ZetinS2Extension',
         colors=['#2E9E6A', '#278A5C', '#1F7550'],
         description='2회차 선을 따라 움직이는 로봇: 움직이기·검은 선 찾기·선 따라가기',
         reads_board=True, opcodes=['ze_screen', 'ze_start', 'ze_go', 'ze_stop', 'ze_black', 'ze_follow']),
    dict(file='ZETIN_3회차_장애물.mext', eid='ext_zetin_s3', cat='cate_zetin_s3',
         name='ZETIN 3회차 장애물', cls='ZetinS3Extension',
         colors=['#E08A1E', '#C77A18', '#AD6A13'],
         description='3회차 장애물을 발견하고 대응하는 로봇: 물건 찾기·치우기 (2회차 확장과 함께)',
         opcodes=['ze_near', 'ze_clear']),
    dict(file='ZETIN_4회차_신호등.mext', eid='ext_zetin_s4', cat='cate_zetin_s4',
         name='ZETIN 4회차 신호등', cls='ZetinS4Extension',
         colors=['#D9474F', '#C23E46', '#A8353C'],
         description='4회차 자율주행 미션: 신호등 블록 (2·3회차 확장과 함께)',
         opcodes=['ze_light', 'ze_wait_green']),
    dict(file='ZETIN_멘토.mext', eid='ext_zetin_mentor', cat='cate_zetin_mentor',
         name='ZETIN 멘토', cls='ZetinMentorExtension',
         colors=['#6B7280', '#5B616D', '#4B515B'],
         description='멘토용 점검·설정 블록 (맞춘 값은 로봇에 저장된다)',
         opcodes=['zm_print', 'zm_trim', 'zm_line', 'zm_speed', 'zm_arm', 'zm_detour', 'zm_color']),
]


def main():
    OUTDIR.mkdir(exist_ok=True)
    seen = {}
    for s in SESSIONS:
        for op in s['opcodes']:
            if op in seen:
                raise SystemExit(op + ' 블록이 ' + seen[op] + '와 겹친다')
            seen[op] = s['name']
        bm.build(out=OUTDIR / s['file'], eid=s['eid'], cat=s['cat'], name=s['name'],
                 colors=s['colors'], description=s['description'], cls=s['cls'],
                 opcodes=s['opcodes'], write_blocks_json=False,
                 handler=screen_ext.reader_js() if s.get('reads_board') else None)
    screen_ext.build(OUTDIR / 'ZETIN_로봇화면.mext')
    unused = [o for o, *_ in bm.EASY_SPECS if o not in seen]
    print('확장에 안 넣은 블록:', ', '.join(unused) or '없음')


if __name__ == '__main__':
    main()
