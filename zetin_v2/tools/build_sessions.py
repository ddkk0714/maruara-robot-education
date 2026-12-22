#!/usr/bin/env python3
"""회차별 mBlock 확장 3개 만들기 (ZETIN_2회차_선.mext / 3회차_장애물 / 4회차_신호등).

교안(2·3·4회차)에 맞춰 ZETIN_Robot.mext의 블록을 회차별로 나눈다.
  - 확장끼리 블록이 겹치지 않는다 (센서 값 시리얼 모니터로 보내기만 회차마다 있음).
  - 3회차는 2회차 확장과 함께, 4회차는 2·3회차 확장과 함께 쓴다 (예제도 그렇게 되어 있음).
  - 세 확장 모두 같은 ZetinRobot.h를 넣는다. 헤더에 include guard가 있고 .cpp가 없어서
    한 프로젝트에 같이 불러와도 중복 정의가 생기지 않는다. 반드시 세 개를 같이 다시 만든다.

사용 (zetin_v2 폴더에서):  python tools/build_sessions.py   → sessions/*.mext
"""
from pathlib import Path
import build_mext as bm

OUTDIR = bm.V2 / 'sessions'

SESSIONS = [
    dict(file='ZETIN_2회차_선.mext', eid='ext_zetin_s2', cat='cate_zetin_s2',
         name='ZETIN 2회차 선', cls='ZetinS2Extension',
         colors=['#2E9E6A', '#278A5C', '#1F7550'],
         description='2회차 선을 따라 움직이는 로봇: 바퀴·IR 센서·선 따라가기 블록',
         opcodes=[
             # 학생 블록
             'zr_wait_start', 'zr_wheel', 'zr_drive', 'zr_drive_for', 'zr_stop',
             'zr_ir_value', 'zr_sees_line', 'zr_move', 'zr_follow_line', 'zr_print',
             # ⚙ 멘토 설정
             'zr_set_wheels', 'zr_set_trim', 'zr_set_line_lr', 'zr_set_line_speed',
             # 도전 (부드럽게 따라가기)
             'zr_set_ir_range', 'zr_set_smooth', 'zr_blackness', 'zr_follow_smooth',
         ]),
    dict(file='ZETIN_3회차_장애물.mext', eid='ext_zetin_s3', cat='cate_zetin_s3',
         name='ZETIN 3회차 장애물', cls='ZetinS3Extension',
         colors=['#E08A1E', '#C77A18', '#AD6A13'],
         description='3회차 장애물을 발견하고 대응하는 로봇: 초음파·밀개·팔·피해 가기 블록 (2회차 확장과 함께)',
         opcodes=[
             'zr_distance', 'zr_obstacle', 'zr_wait_clear',
             'zr_push', 'zr_arm_angle', 'zr_arm', 'zr_arm_sweep',
             'zr_detour', 'zr_find_line', 'zr_print',
             'zr_set_arm', 'zr_set_arm_speed', 'zr_set_detour', 'zr_set_obstacle_speed',
         ]),
    dict(file='ZETIN_4회차_신호등.mext', eid='ext_zetin_s4', cat='cate_zetin_s4',
         name='ZETIN 4회차 신호등', cls='ZetinS4Extension',
         colors=['#D9474F', '#C23E46', '#A8353C'],
         description='4회차 자율주행 미션: 컬러 센서 신호등 블록 (2·3회차 확장과 함께)',
         opcodes=['zr_light_is', 'zr_color_code', 'zr_wait_red', 'zr_print', 'zr_set_color']),
]


def main():
    OUTDIR.mkdir(exist_ok=True)
    seen = {}
    for s in SESSIONS:
        for op in s['opcodes']:
            if op != 'zr_print' and op in seen:
                raise SystemExit(op + ' 블록이 ' + seen[op] + '와 겹친다')
            seen[op] = s['name']
        bm.build(out=OUTDIR / s['file'], eid=s['eid'], cat=s['cat'], name=s['name'],
                 colors=s['colors'], description=s['description'], cls=s['cls'],
                 opcodes=s['opcodes'], write_blocks_json=False)
    unused = [o for o, *_ in bm.ALL_SPECS if o not in seen]
    print('회차 확장에 안 넣은 블록:', ', '.join(unused) or '없음')


if __name__ == '__main__':
    main()
