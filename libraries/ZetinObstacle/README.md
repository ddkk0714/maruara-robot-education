# ZetinObstacle — 3회차 장애물 미션 블록

mBlock 확장 **ZETIN 장애물**([`ZETIN_Obstacle.mext`](../../ZETIN_Obstacle.mext))이 부르는 함수 모음입니다.
블록 목록, 값 범위, CAD 치수, 테스트 시나리오는 [`docs/obstacle.md`](../../docs/obstacle.md)에 있습니다.

| 파일 | 내용 |
| --- | --- |
| `src/ZetinObstacle.h` | 감지·밀어내기·로봇 팔·피해 가기·선 찾기·기다리기·설정 함수 |
| `tools/build_obstacle.py` | `.mext` 빌드 (팀 서보 빌드 스크립트와 같은 방식) |
| `extras/test/` | PC 로직 테스트 17개 (`sh extras/test/run_test.sh`) |

- 의존: `mission/arduino_backup/mission_full/src`의 공유 헤더 (ZetinSensorsMB·ZetinMotor·ZetinServo, 핀맵 수정본). `.mext`에 함께 들어가므로 이 확장만 설치해도 코드가 만들어진다.
- 팔 블록은 항상 모터를 먼저 멈춘다 (서보·모터 동시 구동 금지).
- 기다리는 블록은 모두 최대 시간이 있다 (무한 대기 없음).
- 확인: UNO 컴파일 통과(경고 없음), PC 테스트 17/17, mBlock 5.6.0 설치·코드 생성. **실제 UNO 업로드와 서보·모터 실기는 아직이다.**
