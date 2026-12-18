"""Pack backgrounds for soju (812x270 UI, drawn at 2x). The plugin draws header, knobs and text on top,
so the skin only carries texture, glow and a quiet pack motif."""
import math
import cairocffi as cairo

W, H, S = 812, 270, 2
KY, KN = 96, 84


def _rgb(h):
    h = h.lstrip('#')
    return tuple(int(h[i:i + 2], 16) / 255 for i in (0, 2, 4))


def draw_background(path, accent, name, motif=None):
    ar, ag, ab = _rgb(accent)
    surf = cairo.ImageSurface(cairo.FORMAT_RGB24, W * S, H * S)
    c = cairo.Context(surf)
    c.scale(S, S)
    g = cairo.LinearGradient(0, 0, 0, H)
    g.add_color_stop_rgb(0, 0.078, 0.084, 0.10)
    g.add_color_stop_rgb(1, 0.042, 0.046, 0.056)
    c.set_source(g); c.paint()
    rg = cairo.RadialGradient(W * 0.5, KY + KN * 0.55, 10, W * 0.5, KY + KN * 0.55, W * 0.58)
    rg.add_color_stop_rgba(0, ar, ag, ab, 0.11)
    rg.add_color_stop_rgba(1, ar, ag, ab, 0.0)
    c.set_source(rg); c.paint()
    # motif, very quiet, in the lower half
    c.set_line_width(1.0)
    if motif == 'waves':          # synth: stacked oscilloscope traces
        for k in range(7):
            c.set_source_rgba(ar, ag, ab, 0.05 - k * 0.005)
            y0 = 150 + k * 11
            for x in range(0, W + 1, 2):
                y = y0 + 9 * math.sin(x / (38 + k * 9)) * math.sin(x / 260 + k)
                (c.move_to if x == 0 else c.line_to)(x, y)
            c.stroke()
    elif motif == 'drawbars':     # organ: nine drawbars
        for k in range(9):
            hgt = [60, 52, 60, 40, 30, 20, 26, 14, 40][k]
            c.set_source_rgba(ar, ag, ab, 0.045)
            c.rectangle(W - 300 + k * 30, H - 34 - hgt, 14, hgt); c.fill()
    elif motif == 'keys':         # keys: a strip of piano keys at the bottom
        c.set_source_rgba(1, 1, 1, 0.025)
        for k in range(0, W, 14):
            c.rectangle(k + 1, H - 60, 12, 30); c.fill()
        c.set_source_rgba(0, 0, 0, 0.25)
        for k in range(0, W, 14):
            if (k // 14) % 7 not in (2, 6):
                c.rectangle(k + 10, H - 60, 8, 18); c.fill()
    else:                         # rings
        for k in range(6):
            c.set_source_rgba(ar, ag, ab, 0.05 - k * 0.006)
            c.save(); c.translate(W * 0.5, KY + KN * 0.5); c.scale(1.0, 0.32)
            c.arc(0, 0, 180 + k * 60, 0, 2 * math.pi); c.restore(); c.stroke()
    # dot grid
    c.set_source_rgba(1, 1, 1, 0.03)
    for y in range(68, H - 30, 8):
        for x in range(4, W, 8):
            c.rectangle(x, y, 0.8, 0.8)
    c.fill()
    surf.write_to_png(path)
