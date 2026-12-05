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

    def test_single_point(self):
        self.assertEqual(svg2plot.normalise([(3, 3)], area=(10, 10)), [(0.5, 0.5)])


class CliTest(unittest.TestCase):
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
