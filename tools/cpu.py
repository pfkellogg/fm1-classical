"""cpu.py [preset] [notes]: BIG SCREEN CLASSICAL's processor cost in Joakim Eriksson's FM-1 emulator (FM1_STRICT: real
cycles): the instrument picked over USB (program change), then a chord held; the clock is lowered until the sound
breaks up. Prints the lowest clock that keeps up, as a share of the FM-1's 240 MHz."""
import os, re, subprocess, sys, tempfile
EMU = os.path.expanduser('~/claude-apps/ref/fm1-emu/target/release/fm1-live')
FW = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'app', 'build', 'big-screen-classical.fwsc')
preset = int(sys.argv[1]) if len(sys.argv) > 1 else 17
nn = int(sys.argv[2]) if len(sys.argv) > 2 else 7
NOTES = [48, 55, 60, 64, 67, 72, 76, 79, 84, 88, 91, 96, 43, 36][:nn]

def run(mhz, ms):
    sends = [f'2500:C0{preset:02X}00'] + [f'{3000 + 15 * i}:90{n:02X}64' for i, n in enumerate(NOTES)]
    with tempfile.TemporaryDirectory() as tmp:
        env = dict(os.environ, FM1_STRICT='1', FM1_NO_PLAY='1', FM1_USB_SEND=';'.join(sends), FM1_USB_WAV=f'{tmp}/u.raw')
        r = subprocess.run([EMU, '--fwsc', FW, '--mhz', str(mhz), '--usb', '--shot', str(ms)], env=env, capture_output=True,
                           text=True, timeout=1200, cwd=tmp)
        m = re.search(r'starved: (\d+)', r.stdout)
        return int(m[1]) if m else None

def held(mhz):
    a, b = run(mhz, 3600), run(mhz, 6100)
    return None if a is None or b is None else b - a

lo, hi = 20, 240
h = held(240)
print(f'preset {preset}, {nn} notes, 240 MHz: breakups while held {h}', flush=True)
if h is not None and h < 3:
    while hi - lo > 6:
        mid = (lo + hi) // 2
        h = held(mid)
        hi, lo = (mid, lo) if h is not None and h < 3 else (hi, mid)
    print(f'keeps up from {hi} MHz = {round(100 * hi / 240)}% of the FM-1')
