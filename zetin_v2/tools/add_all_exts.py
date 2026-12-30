#!/usr/bin/env python3
"""예제(.mblock)를 열면 ZETIN 확장 5종이 모두 들어 있게 만든다.

블록·그림은 건드리지 않고 mscratch.json의 extensions 목록에만 더한다.
그래서 mBlock에서 직접 고친 예제에도 써도 된다. 여러 번 실행해도 결과가 같다.

사용:  python tools/add_all_exts.py [폴더 ...]     (기본: sessions/)
예제를 다시 만들었으면(make_session_examples.py, make_screen_example.py) 마지막에 실행한다.
"""
import io
import json
import sys
from pathlib import Path
from zipfile import ZipFile

VERSION = '2.7.4'
EXTS = ['ext_zetin_s2', 'ext_zetin_s3', 'ext_zetin_s4', 'ext_zetin_mentor', 'ext_zetin_screen']


def patch(path):
    data = path.read_bytes()
    out = io.BytesIO()
    with ZipFile(io.BytesIO(data)) as src, ZipFile(out, 'w') as dst:
        for info in src.infolist():
            body = src.read(info)
            if info.filename == 'mscratch.json':
                meta = json.loads(body)
                old = meta['extensions']
                new = {k: v for k, v in old.items() if k not in EXTS}   # sprites, stage, arduino_uno가 먼저
                for e in EXTS:
                    new[e] = {'isScratch': False, 'version': VERSION}
                if old == new and list(old) == list(new):
                    return False
                meta['extensions'] = new
                body = json.dumps(meta, ensure_ascii=False).encode()
            dst.writestr(info, body)
    path.write_bytes(out.getvalue())
    return True


if __name__ == '__main__':
    roots = [Path(a) for a in sys.argv[1:]] or [Path(__file__).resolve().parents[1] / 'sessions']
    for root in roots:
        for f in sorted(root.rglob('*.mblock')):
            print('바꿈  ' if patch(f) else '그대로', f.name)
