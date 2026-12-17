import csv
import ctypes as c
import json
import os
from pathlib import Path
import re
import signal
import struct
import subprocess
import time
import zlib

out = Path('results')
csv_file = out / 'drive.csv'


def load(lib, name, result, *args):
    f = getattr(lib, name)
    f.restype, f.argtypes = result, args
    return f


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def wait_for(read, reason, timeout=4):
    end = time.monotonic() + timeout
    while time.monotonic() < end:
        value = read()
        if value:
            return value
        time.sleep(.04)
    raise RuntimeError(reason)


require(os.environ.get('XAUTHORITY') == str(Path.cwd() / 'auth') and
        Path('auth').is_file() and os.environ['DISPLAY'] != ':0', 'Use run.sh --verify')
X = c.CDLL("libX11.so.6")
Xtst = c.CDLL("libXtst.so.6")
ptr, window, integer, uint = c.c_void_p, c.c_ulong, c.c_int, c.c_uint
display = load(X, 'XOpenDisplay', ptr, c.c_char_p)(None)
require(display, "Cannot connect to nested X11 display")
root = load(X, 'XDefaultRootWindow', window, ptr)(display)
move = load(Xtst, 'XTestFakeMotionEvent', integer, ptr, integer, integer, integer, window)
press = load(Xtst, 'XTestFakeButtonEvent', integer, ptr, uint, integer, window)
sync = load(X, 'XSync', integer, ptr, integer)


def point(x, y):
    move(display, 0, x, y, 0)
    sync(display, 0)


def click(x, y, button=1):
    point(x, y)
    time.sleep(.045)
    for down in [1, 0]:
        move(display, 0, x, y, 0)
        press(display, button, down, 0)
        sync(display, 0)
        time.sleep(.05)


class XImage(c.Structure):
    _fields_ = [('width', integer), ('height', integer), ('xoffset', integer),
                ('format', integer), ('data', ptr), ('order', integer),
                ('unit', integer), ('bits', integer), ('pad', integer),
                ('depth', integer), ('stride', integer), ('bpp', integer)]


get_image = load(X, 'XGetImage', c.POINTER(XImage), ptr, window,
                 integer, integer, uint, uint, window, integer)
destroy = load(X, 'XDestroyImage', integer, c.POINTER(XImage))


def screenshot(name):
    w, h = 1120, 710
    buf = get_image(display, root, 0, 0, w, h, ~0, 2)
    require(buf, 'XGetImage failed')
    try:
        im = buf.contents
        require((im.bpp, im.order, im.stride) == (32, 0, w * 4), 'Unexpected X11 pixel format')
        raw = c.string_at(im.data, im.stride*h)
    finally:
        destroy(buf)
    rgb = bytearray(w*h*3)
    rgb[::3], rgb[1::3], rgb[2::3] = raw[2::4], raw[1::4], raw[::4]
    rows = b''.join(b'\0' + rgb[i:i+w*3] for i in range(0, len(rgb), w*3))

    def chunk(kind, data):
        return struct.pack('!I', len(data)) + kind + data + struct.pack('!I', zlib.crc32(kind+data))
    header = struct.pack('!2I5B', w, h, 8, 2, 0, 0, 0)
    (out / (name+'.png')).write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR', header)
                                       + chunk(b'IDAT', zlib.compress(rows, 2)) + chunk(b'IEND', b''))


def rows():
    if not csv_file.exists():
        return []
    with csv_file.open() as fp:
        return [r for r in csv.DictReader(fp) if r.get('tray_y')]


def event(kind, count=1):
    def find():
        items = [r for r in rows() if r['event'] == kind]
        return items[count-1] if len(items) >= count else None
    return wait_for(find, f'Missing event {kind} #{count}')


def windows():
    return subprocess.check_output(['xwininfo', '-root', '-tree'], text=True)


def menu_rect():
    for w, h, x, y in re.findall(r'\s(\d+)x(\d+)[+-]\d+[+-]\d+\s+\+(\d+)\+(\d+)', windows()):
        if 90 <= int(w) <= 220 and 60 <= int(h) <= 118 and int(y) > 480:
            return tuple(map(int, (w,h,x,y)))


def tray_action(count, restore):
    docked = event('tray_ready', count)
    info = wait_for(lambda: next((r for r in reversed(rows())
                     if int(r['elapsed_ns']) >= int(docked['elapsed_ns'])
                     and r['hidden'] == '1' and int(r['tray_y']) >= 676), None),
                    'Tray did not dock')
    x, y = int(info['tray_x']), int(info['tray_y'])
    require(0 < x < 1120 and 676 <= y < 710, f'Unexpected tray position {x},{y}')
    click(x, y, 3)
    event('menu', count)
    (out / f'menu-{count}.txt').write_text(windows())
    w, h, mx, my = wait_for(menu_rect, 'Could not find tray popup')
    tx, ty = mx+w//2, my+(h//4 if restore else h*3//4)
    point(tx, ty)
    time.sleep(.18)
    screenshot('09-restore-menu' if restore else '12-exit-menu')
    click(tx, ty)


def exercise(app):
    event('start')
    point(740, 689)
    wait_for(lambda: any(int(r['paints']) >= 2 for r in rows()), 'First frame missing')
    screenshot('01-start')
    (out / 'windows.txt').write_text(windows())
    for i, speed in enumerate((36,72,108,144)):
        click(138+105*i, 628)
        r = event('speed', i+1)
        require(int(r['kmh']) == speed, 'Wrong speed')
        time.sleep(1.1)
        screenshot(f'0{i+2}-speed-{speed}')
    first = rows()[-1]
    app.send_signal(signal.SIGSTOP)
    try:
        time.sleep(.22)
    finally:
        app.send_signal(signal.SIGCONT)
    click(994,30)
    event('details_on')
    time.sleep(.45)
    last = rows()[-1]
    extra = sum(sign*(int(r['expirations'])-int(r['callbacks']))
                for sign,r in ((1,last),(-1,first)))
    require(extra >= 8, 'Missed accumulated timer expirations')
    screenshot('06-details')
    click(994,30)
    event('details_off')
    click(243,628)
    event('speed',5)
    wait_for(lambda: .25 < float(rows()[-1]['x'])/1120 < .54, 'Missed mid-track view', 11)
    screenshot('07-foreground')
    click(1082, 30)
    event('hide')
    event('tray_ready')
    screenshot('08-tray')
    time.sleep(5)
    tray_action(1, True)
    event('restore')
    time.sleep(.3)
    screenshot('10-restored')
    click(1082, 30)
    event('hide',2)
    event('tray_ready',2)
    screenshot('11-hidden')
    tray_action(2, False)
    require(app.wait(timeout=5) == 0, 'Tray exit failed')
    time.sleep(.35)
    screenshot('13-exited')
    require('Coast Drive' not in windows(), 'Window still present after exit')
    return extra


def analyse(extra):
    trace = rows()
    speeds = {}
    for a,b in zip(trace,trace[1:]):
        dt = int(b['elapsed_ns'])-int(a['elapsed_ns'])
        ds = int(b['distance_nm'])-int(a['distance_nm'])
        require(dt >= 0 and ds*36 == int(a['kmh'])*10*dt, 'Speed discontinuity')
        laps, remaining = divmod(int(b['distance_nm']), 200_000_000_000)
        f = remaining/200_000_000_000
        require(int(b['laps']) == laps and abs(float(b['x'])-62-996*f)<.001 and
                abs(float(b['y'])-46-428*f)<.001, 'Position does not match route')
        if dt > 0:
            speeds[a['kmh']] = round(3.6*ds/dt, 3)
    require(sorted(speeds.values()) == [36,72,108,144], 'Missing speed')
    hide, back, end = event('hide'), event('restore'), event('exit')
    diff = lambda key: int(back[key])-int(hide[key])
    require(diff('elapsed_ns') >= 5_000_000_000 and diff('distance_nm') > 0, 'No hidden motion')
    require(diff('paints') == 0 and diff('expirations') > 0, 'Hidden rendering/timer failure')
    require(diff('background_ns') == diff('elapsed_ns'), 'Background accounting error')
    require(int(end['max_batch']) >= 5 and int(end['expirations']) > int(end['callbacks']),
            'Missed delayed read')
    require(int(end['laps']) >= 1, 'No completed lap')
    results = dict(speed_kmh=speeds, laps=int(end['laps']), samples=len(trace),
                   hidden_seconds=diff('elapsed_ns')/1e9, hidden_metres=diff('distance_nm')/1e9,
                   hidden_paints=diff('paints'), hidden_expirations=diff('expirations'),
                   expirations=int(end['expirations']), callbacks=int(end['callbacks']),
                   max_batch=int(end['max_batch']), extra_during_delay=extra, tray_exit=0)
    (out / 'checks.json').write_text(json.dumps(results, indent=2)+'\n')
    print('PASS  four speeds / position / laps / hidden timer / restore / tray exit')
    for k,v in results.items():
        print(f'{k:22} {v}')


if __name__ == '__main__':
    process = subprocess.Popen(['./coast', str(csv_file)])
    try:
        analyse(exercise(process))
    finally:
        if process.poll() is None:
            process.terminate()
            process.wait(timeout=4)
        load(X,'XCloseDisplay',integer,ptr)(display)
