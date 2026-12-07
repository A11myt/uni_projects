"""Tests for svg2plot.py, run by tools/host-check/check.sh."""
import os
import re
import sys
import tempfile
import unittest
import xml.etree.ElementTree as ET

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import svg2plot  # noqa: E402

# What XY_Plotter's parsePoint() accepts (plus comment lines).
FIRMWARE_LINE = re.compile(r"^[-+]?(\d+\.?\d*|\.\d+),[-+]?(\d+\.?\d*|\.\d+)$")


def close(a, b, eps=1e-6):
    return abs(a[0] - b[0]) < eps and abs(a[1] - b[1]) < eps


class PathTest(unittest.TestCase):
    def test_absolute_and_relative_lines(self):
        pts = svg2plot.path_points("M10 10 L20 10 l0 5 H0 v-5 Z")
        self.assertEqual(pts, [(10, 10), (20, 10), (20, 15), (0, 15), (0, 10), (10, 10)])

    def test_implicit_lineto_after_moveto(self):
        self.assertEqual(svg2plot.path_points("m1,1 2,0 0,2"), [(1, 1), (3, 1), (3, 3)])

    def test_compact_numbers(self):
        # "1-2" and ".5.5" are valid SVG number sequences.
        self.assertEqual(svg2plot.path_points("M1-2L.5.5"), [(1, -2), (0.5, 0.5)])

    def test_cubic_curve_ends_on_endpoint(self):
        pts = svg2plot.path_points("M0 0 C0 10 10 10 10 0")
        self.assertEqual(len(pts), 1 + svg2plot.CURVE_SEGMENTS)
        self.assertTrue(close(pts[-1], (10, 0)))
        # Midpoint of this symmetric curve is at (5, 7.5).
        self.assertTrue(close(pts[1 + svg2plot.CURVE_SEGMENTS // 2 - 1], (5, 7.5)))

    def test_smooth_and_quadratic(self):
        pts = svg2plot.path_points("M0 0 Q5 10 10 0 T20 0 S30 -10 30 0")
        self.assertTrue(close(pts[-1], (30, 0)))
        # T reflects the Q control point: the second hump goes below zero.
        second = pts[1 + svg2plot.CURVE_SEGMENTS:1 + 2 * svg2plot.CURVE_SEGMENTS]
        self.assertLess(min(p[1] for p in second), 0)

    def test_each_moveto_starts_a_stroke(self):
        strokes = svg2plot.path_strokes("M0 0 L1 0 M5 5 l1 1 m2 2 h3")
        self.assertEqual(strokes, [[(0, 0), (1, 0)], [(5, 5), (6, 6)], [(8, 8), (11, 8)]])
        # Z closes to the start of the current subpath, not of the path.
        strokes = svg2plot.path_strokes("M0 0 L1 0 M5 5 L6 5 L6 6 Z")
        self.assertEqual(strokes[1][-1], (5, 5))

    def test_bad_path(self):
        with self.assertRaises(ValueError):
            svg2plot.path_points("10 10")
        with self.assertRaises(ValueError):
            svg2plot.path_points("M10")


class ShapeTest(unittest.TestCase):
    def test_shapes(self):
        root = ET.fromstring(
            '<svg xmlns="http://www.w3.org/2000/svg">'
            '<rect x="0" y="0" width="10" height="5"/>'
            '<polygon points="0,0 1,0 1,1"/>'
            '<circle cx="5" cy="5" r="2"/>'
            '<line x1="1" y1="2" x2="3" y2="4"/>'
            '</svg>')
        pts = svg2plot.svg_points(root)
        self.assertEqual(pts[:5], [(0, 0), (10, 0), (10, 5), (0, 5), (0, 0)])
        self.assertEqual(pts[5:9], [(0, 0), (1, 0), (1, 1), (0, 0)])
        circle = pts[9:9 + svg2plot.CIRCLE_SEGMENTS + 1]
        self.assertTrue(close(circle[0], (7, 5)))
        self.assertTrue(close(circle[-1], (7, 5)))
        self.assertEqual(pts[-2:], [(1, 2), (3, 4)])
        self.assertEqual(len(svg2plot.svg_strokes(root)), 4)  # one per shape


class NormaliseTest(unittest.TestCase):
    def test_square_stays_square_on_the_plotter(self):
        pts = svg2plot.normalise([(0, 0), (100, 0), (100, 100), (0, 100)],
                                 area=(1000, 500), margin=0)
        width, height = 1000, 500
        steps = [(x * width, y * height) for x, y in pts]
        side_x = steps[1][0] - steps[0][0]
        side_y = steps[2][1] - steps[1][1]
        self.assertAlmostEqual(side_x, side_y)  # undistorted
        self.assertAlmostEqual(side_y, 500)     # limited by the height
        self.assertAlmostEqual(steps[0][0], 250)  # centred horizontally

    def test_inside_unit_range_and_deduplicated(self):
        pts = svg2plot.normalise([(5, 5), (5, 5), (-3, 9), (40, -1)])
        self.assertEqual(len(pts), 3)
        for x, y in pts:
            self.assertTrue(0 <= x <= 1 and 0 <= y <= 1)

    def test_strokes_share_one_scale(self):
        strokes = svg2plot.normalise_strokes([[(0, 0), (10, 0)], [(0, 10), (10, 10), (10, 10)]],
                                             area=(100, 100), margin=0)
        self.assertEqual(strokes, [[(0, 0), (1, 0)], [(0, 1), (1, 1)]])
        self.assertEqual(svg2plot.normalise_strokes([[], []]), [])

    def test_join_strokes(self):
        joined = svg2plot.join_strokes([[(0, 0), (1, 0)], [(1, 0), (1, 1)], [(0, 1)]])
        self.assertEqual(joined, [[(0, 0), (1, 0), (1, 1), (0, 1)]])

    def test_single_point(self):
        self.assertEqual(svg2plot.normalise([(3, 3)], area=(10, 10)), [(0.5, 0.5)])


class OrderTest(unittest.TestCase):
    AREA = (100, 100)

    def test_nearest_stroke_first_and_reversed(self):
        far = [(0.8, 0.1), (0.4, 0.5)]
        near = [(0.3, 0.9), (0.1, 0.9)]  # its end is nearest to home (0, 1)
        ordered = svg2plot.order_strokes([far, near], self.AREA)
        self.assertEqual(ordered, [[(0.1, 0.9), (0.3, 0.9)], [(0.4, 0.5), (0.8, 0.1)]])

    def test_closed_stroke_is_rotated_and_stays_closed(self):
        square = [(0.6, 0.5), (0.6, 0.9), (0.2, 0.9), (0.2, 0.5), (0.6, 0.5)]
        (ordered,) = svg2plot.order_strokes([square], self.AREA)
        self.assertEqual(ordered[0], (0.2, 0.9))
        self.assertEqual(ordered[-1], ordered[0])
        self.assertEqual(len(ordered), len(square))
        self.assertEqual(set(ordered), set(square))

    def test_travel_never_gets_longer_on_a_grid(self):
        # Short dashes in a scrambled order: the optimiser must not lose a
        # stroke and should cut the travel a lot.
        dashes = [[(x / 10, y / 10), (x / 10 + 0.05, y / 10)]
                  for y in range(1, 9) for x in range(1, 9)]
        scrambled = dashes[::7] + [d for i, d in enumerate(dashes) if i % 7]
        ordered = svg2plot.order_strokes(scrambled, self.AREA)
        self.assertEqual(sorted(map(sorted, ordered)), sorted(map(sorted, scrambled)))
        draw_before, travel_before = svg2plot.path_lengths(scrambled, self.AREA)
        draw_after, travel_after = svg2plot.path_lengths(ordered, self.AREA)
        self.assertAlmostEqual(draw_before, draw_after)
        self.assertLess(travel_after, travel_before / 2)


def run_cli(svg_text, *extra):
    """Runs main() on an SVG string, returns the non-comment output lines."""
    with tempfile.TemporaryDirectory() as tmp:
        svg = os.path.join(tmp, "in.svg")
        out = os.path.join(tmp, "OUT.TXT")
        with open(svg, "w") as handle:
            handle.write(svg_text)
        stderr = sys.stderr
        sys.stderr = open(os.devnull, "w")
        try:
            status = svg2plot.main([svg, "-o", out] + list(extra))
        finally:
            sys.stderr.close()
            sys.stderr = stderr
        if status != 0:
            return None
        with open(out) as handle:
            return [line for line in handle.read().splitlines() if not line.startswith("#")]


TWO_SHAPES = ('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100">'
              '<rect x="60" y="10" width="30" height="30"/>'
              '<line x1="40" y1="90" x2="10" y2="90"/></svg>')


class CliTest(unittest.TestCase):
    def test_strokes_are_separated_by_up(self):
        lines = run_cli(TWO_SHAPES, "--keep-order")
        self.assertEqual(lines.count("up"), 1)
        self.assertEqual(len(lines), 5 + 1 + 2)
        self.assertEqual(lines[5], "up")
        for line in lines:
            if line != "up":
                self.assertRegex(line, FIRMWARE_LINE)

    def test_keep_order(self):
        # The line (bottom left) is nearer to home than the rect, so it is
        # drawn first and from its left end, unless --keep-order is given.
        lines = run_cli(TWO_SHAPES)
        self.assertEqual(lines[2], "up")
        self.assertLess(lines[0], lines[1])
        self.assertEqual(run_cli(TWO_SHAPES, "--keep-order")[5], "up")

    def test_single_stroke_has_no_up(self):
        lines = run_cli(TWO_SHAPES, "--single-stroke")
        self.assertNotIn("up", lines)
        self.assertEqual(len(lines), 7)

    def test_output_is_readable_by_the_firmware(self):
        with tempfile.TemporaryDirectory() as tmp:
            svg = os.path.join(tmp, "star.svg")
            out = os.path.join(tmp, "STAR.TXT")
            with open(svg, "w") as handle:
                handle.write('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100">'
                             '<path d="M50 5 L61 40 L98 40 L68 62 L79 97 L50 75 '
                             'L21 97 L32 62 L2 40 L39 40 Z"/></svg>')
            stderr = sys.stderr
            sys.stderr = open(os.devnull, "w")
            try:
                self.assertEqual(svg2plot.main([svg, "-o", out]), 0)
            finally:
                sys.stderr.close()
                sys.stderr = stderr
            with open(out) as handle:
                lines = handle.read().splitlines()
        points = [line for line in lines if not line.startswith("#")]
        self.assertEqual(len(points), 11)
        for line in points:
            self.assertRegex(line, FIRMWARE_LINE)
        self.assertEqual(points[0], points[-1])  # closed outline


if __name__ == "__main__":
    unittest.main()
