"""우노 연결 속도 맞추기 (모든 ZETIN 보드 확장에 들어간다).

mBlock은 우노에 115200으로 연결하고, 그 연결로 업로드와 로봇 화면 값 읽기를 모두 한다.
그런데 16MHz 우노는 115200을 정확히 못 만들고 실제로는 117647로 통신한다(2.1% 빠름).
보드의 클럭까지 조금 빠르면 값이 깨져서 업로드가 실패한다.
실제 속도에 가까운 118500으로 연결하면 그런 보드와 보통 보드가 모두 맞는다.
그래도 안 맞는 보드는 보드 '설정' 메뉴에서 115200으로 바꾼다(노트북에 저장, 다시 연결하면 적용).
"""
DEFAULT, OTHER = 118500, 115200

JS = '''
  // 우노 연결 속도 (board_baud.py)
  const BAUD_KEY = 'zetinBaud', BAUD_ITEM = 'zetin_baud';
  const readBaud = () => {
    try { return localStorage.getItem(BAUD_KEY) === '__OTHER__' ? '__OTHER__' : '__DEFAULT__'; }
    catch (e) { return '__DEFAULT__'; }
  };
  const useBaud = (app, tries) => {
    const exts = app && app._mCtx && app._mCtx.extCtx && app._mCtx.extCtx.exts;
    const uno = exts && exts.get('arduino_uno');
    const info = uno && uno.deviceInfo;
    const port = info && info.options && info.options.connect && info.options.connect.serialport;
    if (!port) {  // 우노가 아직 안 열렸으면 잠시 뒤에 다시
      if (tries > 0) setTimeout(() => useBaud(app, tries - 1), 500);
      return;
    }
    port.baudRate = readBaud();
    const target = uno._originalInfo && uno._originalInfo.targets;
    if (!target || !Array.isArray(target.settings) || target.settings.some(x => x.id === BAUD_ITEM)) return;
    target.settings.push({
      id: BAUD_ITEM,
      text: '통신 속도 바꾸기 (업로드가 안 될 때)',
      handle: { handle: function () {
        const next = readBaud() === '__DEFAULT__' ? '__OTHER__' : '__DEFAULT__';
        try { localStorage.setItem(BAUD_KEY, next); } catch (e) {}
        port.baudRate = next;
        window.alert('통신 속도를 ' + next + '으로 바꿨어요. [분리]를 누르고 다시 [연결]하세요.', 'info', 6);
      } }
    });
  };
  for (const name of ['onLoad', 'onSelect']) {
    const before = ExtHandler[name];
    ExtHandler[name] = function (app, device) {
      try { useBaud(app, 20); } catch (e) { console.error(e); }
      return typeof before === 'function' ? before.call(this, app, device) : undefined;
    };
  }
'''.replace('__DEFAULT__', str(DEFAULT)).replace('__OTHER__', str(OTHER))
