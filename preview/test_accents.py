"""Exercise live accent changes on ARM and compare Mode 3 VRAM with Lagoon."""
from pathlib import Path
from PIL import Image
import mgba
from mgba import press

rom = bytearray(Path('build/Breeze-T15.6.gba').read_bytes())
# Pinned GBA colors verify compatibility with the original three preferences.
lagoon, mint, sunrise = 12+29*32+27*1024, 18+30*32+15*1024, 31+24*32+9*1024
colors = [('Lagoon', lagoon, 2+13*32+16*1024),
          ('Mint', mint, 5+14*32+8*1024),
          ('Sunrise', sunrise, 17+10*32+3*1024)]
baseline = {}
gallery = Image.new('RGB', (3*240+4*6, 2*160+3*6), '#090f20')


def capture(name, tab=None):
    frame = mgba.screen()
    pixels = memoryview(frame).cast('H')
    if tab is not None:
        # Wind symbol, active tab and label cut-outs on the top bar.
        assert pixels[10*240+6] == accent, (name, 'logo')
        for x in (70,102,129,167):
            assert (pixels[3*240+x] == accent) == (x == tab), (name, 'tab', x)
    if index == 0:
        baseline[name] = pixels
        assert lagoon in pixels, name
        if name in ('Setup','Clock'):
            assert colors[0][2] in pixels, name
        if name == 'Setup':
            assert lagoon in pixels[137*240:149*240]
            assert pixels[72*240+62] == lagoon
        if name.endswith('actions'):
            assert any(lagoon in pixels[y*240+60:y*240+180] for y in range(30,42))
    else:
        # Every accent pixel changes. All other pixels, including status icons
        # and the manual QR, must stay identical between these preview runs.
        change = {lagoon: accent, colors[0][2]: focus}
        for i, old in enumerate(baseline[name]):
            assert pixels[i] == change.get(old,old), (label, name, i%240, i//240, old, pixels[i])
    if name in ('SD','Setup'):
        data,w,h,pitch = mgba.frame
        screen = Image.frombytes('RGB', (w,h), data, 'raw', ['BGR;15','BGRX','BGR;16'][mgba.fmt], pitch)
        gallery.paste(screen, (6+246*index, 6 if name=='SD' else 172))


for index,(label,accent,focus) in enumerate(colors):
    mgba.load(rom)
    mgba.run(80)
    press(3)    # Library > Breeze settings
    for _ in range(5):
        press(5)
    press(8)
    press(5)
    press(5)
    for _ in range(index):
        press(8)
    # Check the live highlight, even before closing the settings list.
    assert memoryview(mgba.screen()).cast('H')[59*240+16] == accent
    press(0)
    capture('SD', 102)
    press(5)    # The preview's initial game is already installed.
    press(8)
    capture('SD actions', 102)
    press(0)
    press(3)
    capture('Library')
    for _ in range(3):
        press(5)
    press(8)
    capture('Save manager')
    press(0)
    press(10)
    capture('NOR', 70)
    press(8)
    capture('NOR actions', 70)
    press(0)
    press(3)
    for _ in range(4):
        press(5)
    press(8)
    capture('Storage', 70)
    press(0)
    press(11)
    press(11)
    capture('Setup', 129)
    press(11)
    capture('Help', 167)
    press(10)
    capture('Setup', 129)
    press(8)
    capture('Clock', 129)
    mgba.dll.retro_unload_game()
    print(label, len(baseline), 'screens OK')

mgba.dll.retro_deinit()
gallery.resize((gallery.width*2,gallery.height*2), Image.Resampling.NEAREST).save('build/Accents-T15.6.png')
