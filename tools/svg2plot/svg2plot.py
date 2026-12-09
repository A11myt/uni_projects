#!/usr/bin/env python3
"""Convert an SVG drawing into a picture file for the XY_Plotter.

The plotter reads plain text, one point per line, ``x,y`` normalised to 0..1
with the origin at the top left (see XY_Plotter/README.md). This script reads
the outlines of an SVG and writes them in that format, scaled to fit the
plotter's drawing area without distorting the aspect ratio.

Supported: <path> (M L H V Z C S Q T, absolute and relative; curves are
flattened, arcs A are replaced by a straight line), <line>, <polyline>,
<polygon>, <rect>, <circle>, <ellipse>. Transforms are ignored (a warning is
printed). Every shape and every subpath (each M in a path) becomes its own
stroke; strokes are separated by a line ``up`` so the plotter lifts the pen
between them. With --single-stroke everything is joined into one continuous
stroke for plotters without a pen lift.

The strokes are reordered to keep the pen-up travel short (nearest stroke
next, open strokes may be drawn backwards, closed outlines may start at any of
their points); --keep-order keeps the document order.

Usage:
    svg2plot.py drawing.svg -o DRAWING.TXT
"""
import argparse
import math
import re
import sys
import xml.etree.ElementTree as ET

# Drawing area of XY_Plotter.ino in steps (width x height).
DEFAULT_AREA = (1189, 820)
CURVE_SEGMENTS = 16
CIRCLE_SEGMENTS = 48

_NUMBER = r"[-+]?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?"
_TOKEN = re.compile(r"([MmLlHhVvZzCcSsQqTtAa])|(" + _NUMBER + ")")


def warn(message):
    print("svg2plot: " + message, file=sys.stderr)


def _tokens(d):
    for command, number in _TOKEN.findall(d):
        yield command if command else float(number)


def _cubic(p0, p1, p2, p3):
    out = []
    for i in range(1, CURVE_SEGMENTS + 1):
        t = i / CURVE_SEGMENTS
        u = 1 - t
        out.append((
            u ** 3 * p0[0] + 3 * u * u * t * p1[0] + 3 * u * t * t * p2[0] + t ** 3 * p3[0],
            u ** 3 * p0[1] + 3 * u * u * t * p1[1] + 3 * u * t * t * p2[1] + t ** 3 * p3[1],
        ))
    return out


def _quadratic(p0, p1, p2):
    out = []
    for i in range(1, CURVE_SEGMENTS + 1):
        t = i / CURVE_SEGMENTS
        u = 1 - t
        out.append((
            u * u * p0[0] + 2 * u * t * p1[0] + t * t * p2[0],
            u * u * p0[1] + 2 * u * t * p1[1] + t * t * p2[1],
        ))
    return out


def path_strokes(d):
    """Return the subpaths of an SVG path 'd' attribute as lists of points.

    Every moveto (M/m) starts a new stroke.
    """
    tokens = list(_tokens(d))
    strokes = []
    points = []
    pos = (0.0, 0.0)
    start = (0.0, 0.0)
    last_control = None  # for S/T
    command = None
    i = 0
    arc_warned = False

    def take(n):
        nonlocal i
        values = tokens[i:i + n]
        if len(values) < n or any(isinstance(v, str) for v in values):
            raise ValueError("bad path data near token %d" % i)
        i += n
        return values

    while i < len(tokens):
        if isinstance(tokens[i], str):
            command = tokens[i]
            i += 1
            if command in "Zz":
                points.append(start)
                pos = start
                last_control = None
                continue
        elif command is None:
            raise ValueError("path data must start with a command")
        rel = command.islower()
        c = command.upper()
        ox, oy = pos if rel else (0.0, 0.0)
        if c == "M":
            x, y = take(2)
            pos = start = (ox + x, oy + y)
            if points:
                strokes.append(points)
            points = [pos]
            command = "l" if rel else "L"  # extra pairs after M are lines
            last_control = None
        elif c == "L":
            x, y = take(2)
            pos = (ox + x, oy + y)
            points.append(pos)
            last_control = None
        elif c == "H":
            (x,) = take(1)
            pos = ((pos[0] if rel else 0.0) + x, pos[1])
            points.append(pos)
            last_control = None
        elif c == "V":
            (y,) = take(1)
            pos = (pos[0], (pos[1] if rel else 0.0) + y)
            points.append(pos)
            last_control = None
        elif c == "C":
            x1, y1, x2, y2, x, y = take(6)
            p1, p2, end = (ox + x1, oy + y1), (ox + x2, oy + y2), (ox + x, oy + y)
            points.extend(_cubic(pos, p1, p2, end))
            last_control, pos = ("C", p2), end
        elif c == "S":
            x2, y2, x, y = take(4)
            if last_control and last_control[0] == "C":
                p1 = (2 * pos[0] - last_control[1][0], 2 * pos[1] - last_control[1][1])
            else:
                p1 = pos
            p2, end = (ox + x2, oy + y2), (ox + x, oy + y)
            points.extend(_cubic(pos, p1, p2, end))
            last_control, pos = ("C", p2), end
        elif c == "Q":
            x1, y1, x, y = take(4)
            p1, end = (ox + x1, oy + y1), (ox + x, oy + y)
            points.extend(_quadratic(pos, p1, end))
            last_control, pos = ("Q", p1), end
        elif c == "T":
            x, y = take(2)
            if last_control and last_control[0] == "Q":
                p1 = (2 * pos[0] - last_control[1][0], 2 * pos[1] - last_control[1][1])
            else:
                p1 = pos
            end = (ox + x, oy + y)
            points.extend(_quadratic(pos, p1, end))
            last_control, pos = ("Q", p1), end
        elif c == "A":
            values = take(7)
            if not arc_warned:
                warn("arc commands (A) are drawn as straight lines")
                arc_warned = True
            pos = (ox + values[5], oy + values[6])
            points.append(pos)
            last_control = None
        else:
            raise ValueError("unsupported path command " + command)
    if points:
        strokes.append(points)
    return strokes


def path_points(d):
    """All points of an SVG path 'd' attribute as one list."""
    return [p for stroke in path_strokes(d) for p in stroke]


def _ellipse(cx, cy, rx, ry):
    return [(cx + rx * math.cos(2 * math.pi * k / CIRCLE_SEGMENTS),
             cy + ry * math.sin(2 * math.pi * k / CIRCLE_SEGMENTS))
            for k in range(CIRCLE_SEGMENTS + 1)]


def _num(element, name, default=0.0):
    value = element.get(name)
    if value is None:
        return default
    match = re.match(_NUMBER, value.strip())
    return float(match.group(0)) if match else default


def _pairs(text):
    numbers = [float(n) for n in re.findall(_NUMBER, text or "")]
    return list(zip(numbers[0::2], numbers[1::2]))


def svg_strokes(root):
    """All supported shapes as strokes (lists of points) in document order."""
    strokes = []
    transform_warned = False
    for element in root.iter():
        tag = element.tag.rsplit("}", 1)[-1]
        if element.get("transform") and not transform_warned:
            warn("transform attributes are ignored")
            transform_warned = True
        if tag == "path":
            strokes.extend(path_strokes(element.get("d", "")))
        elif tag == "line":
            strokes.append([(_num(element, "x1"), _num(element, "y1")),
                            (_num(element, "x2"), _num(element, "y2"))])
        elif tag in ("polyline", "polygon"):
            pts = _pairs(element.get("points"))
            if tag == "polygon" and pts:
                pts.append(pts[0])
            if pts:
                strokes.append(pts)
        elif tag == "rect":
            x, y = _num(element, "x"), _num(element, "y")
            w, h = _num(element, "width"), _num(element, "height")
            strokes.append([(x, y), (x + w, y), (x + w, y + h), (x, y + h), (x, y)])
        elif tag == "circle":
            r = _num(element, "r")
            strokes.append(_ellipse(_num(element, "cx"), _num(element, "cy"), r, r))
        elif tag == "ellipse":
            strokes.append(_ellipse(_num(element, "cx"), _num(element, "cy"),
                                    _num(element, "rx"), _num(element, "ry")))
    return strokes


def svg_points(root):
    """All points of all supported shapes in document order, as one list."""
    return [p for stroke in svg_strokes(root) for p in stroke]


def normalise_strokes(strokes, area=DEFAULT_AREA, margin=0.05):
    """Scale strokes into 0..1 so they fit the plotter area undistorted.

    x and y are normalised separately by the plotter (x * width steps,
    y * height steps), so the uniform scale is computed in steps. Repeated
    points within a stroke are dropped, empty strokes too.
    """
    points = [p for stroke in strokes for p in stroke]
    if not points:
        return []
    min_x = min(p[0] for p in points)
    max_x = max(p[0] for p in points)
    min_y = min(p[1] for p in points)
    max_y = max(p[1] for p in points)
    width, height = area
    usable_w, usable_h = width * (1 - 2 * margin), height * (1 - 2 * margin)
    span_x, span_y = max_x - min_x, max_y - min_y
    scales = []
    if span_x > 0:
        scales.append(usable_w / span_x)
    if span_y > 0:
        scales.append(usable_h / span_y)
    scale = min(scales) if scales else 0.0
    # Centre the drawing in the area.
    offset_x = (width - span_x * scale) / 2
    offset_y = (height - span_y * scale) / 2
    out = []
    for stroke in strokes:
        scaled = []
        for x, y in stroke:
            point = (((x - min_x) * scale + offset_x) / width,
                     ((y - min_y) * scale + offset_y) / height)
            if not scaled or point != scaled[-1]:
                scaled.append(point)
        if scaled:
            out.append(scaled)
    return out


def normalise(points, area=DEFAULT_AREA, margin=0.05):
    """Like normalise_strokes() for a single list of points."""
    strokes = normalise_strokes([points], area, margin)
    return strokes[0] if strokes else []


# Home position of the plotter in normalised image coordinates (bottom left).
HOME = (0.0, 1.0)


def _distance(a, b, area):
    """Distance in motor steps; the plotter moves both axes at once, so a
    move takes as long as its longer axis (Chebyshev distance)."""
    return max(abs(a[0] - b[0]) * area[0], abs(a[1] - b[1]) * area[1])


def path_lengths(strokes, area=DEFAULT_AREA, start=HOME):
    """(draw, travel) length in steps, starting and ending at start."""
    draw = travel = 0.0
    pos = start
    for stroke in strokes:
        travel += _distance(pos, stroke[0], area)
        for a, b in zip(stroke, stroke[1:]):
            draw += _distance(a, b, area)
        pos = stroke[-1]
    travel += _distance(pos, start, area)
    return draw, travel


def order_strokes(strokes, area=DEFAULT_AREA, start=HOME):
    """Greedy nearest-neighbour order to shorten pen-up travel.

    From the current pen position the next stroke is the one with the
    nearest entry point. Open strokes can be entered at either end (they are
    then reversed); closed strokes (first == last point) at any point (they
    are rotated). Not optimal, but simple and usually far better than the
    document order.
    """
    remaining = list(strokes)
    ordered = []
    pos = start
    while remaining:
        best = None  # (distance, index, stroke as it will be drawn)
        for index, stroke in enumerate(remaining):
            closed = len(stroke) > 2 and stroke[0] == stroke[-1]
            if closed:
                ring = stroke[:-1]
                for k, point in enumerate(ring):
                    d = _distance(pos, point, area)
                    if best is None or d < best[0]:
                        best = (d, index, ring[k:] + ring[:k] + [point])
            else:
                for candidate in (stroke, stroke[::-1]):
                    d = _distance(pos, candidate[0], area)
                    if best is None or d < best[0]:
                        best = (d, index, candidate)
        _, index, chosen = best
        ordered.append(chosen)
        pos = chosen[-1]
        del remaining[index]
    return ordered


def join_strokes(strokes):
    """One continuous stroke (for plotters without pen lift)."""
    joined = []
    for stroke in strokes:
        for point in stroke:
            if not joined or point != joined[-1]:
                joined.append(point)
    return [joined] if joined else []


def to_text(strokes, source=""):
    lines = ["# XY_Plotter picture" + (" from " + source if source else ""),
             "# x,y normalised to 0..1, origin top left; 'up' lifts the pen"]
    for index, stroke in enumerate(strokes):
        if index > 0:
            lines.append("up")
        lines += ["%.4f,%.4f" % p for p in stroke]
    return "\n".join(lines) + "\n"


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("svg", help="input SVG file")
    parser.add_argument("-o", "--output", help="output file (default: stdout)")
    parser.add_argument("--area", default="%dx%d" % DEFAULT_AREA,
                        help="plotter drawing area in steps, WIDTHxHEIGHT (default %(default)s)")
    parser.add_argument("--margin", type=float, default=0.05,
                        help="empty border as a fraction of the area (default %(default)s)")
    parser.add_argument("--single-stroke", action="store_true",
                        help="join all shapes into one stroke (plotter without pen lift)")
    parser.add_argument("--keep-order", action="store_true",
                        help="draw the strokes in document order (no travel optimisation)")
    args = parser.parse_args(argv)

    try:
        width, height = (int(v) for v in args.area.lower().split("x"))
    except ValueError:
        parser.error("--area must look like 1189x820")
    if not 0 <= args.margin < 0.5:
        parser.error("--margin must be between 0 and 0.5")

    try:
        root = ET.parse(args.svg).getroot()
        strokes = normalise_strokes(svg_strokes(root), (width, height), args.margin)
    except (ET.ParseError, ValueError, OSError) as error:
        warn(str(error))
        return 1
    if not strokes:
        warn("no drawable shapes found")
        return 1
    area = (width, height)
    before = path_lengths(strokes, area)[1]
    if not args.keep_order:
        strokes = order_strokes(strokes, area)
    draw, travel = path_lengths(strokes, area)
    if args.single_stroke:
        strokes = join_strokes(strokes)

    text = to_text(strokes, args.svg.rsplit("/", 1)[-1])
    if args.output:
        with open(args.output, "w", newline="\n") as handle:
            handle.write(text)
        warn("%d points in %d strokes written to %s"
             % (sum(len(s) for s in strokes), len(strokes), args.output))
        warn("drawing %d steps, pen-up travel %d steps (document order: %d)"
             % (round(draw), round(travel), round(before)))
    else:
        sys.stdout.write(text)
    return 0


if __name__ == "__main__":
    sys.exit(main())
