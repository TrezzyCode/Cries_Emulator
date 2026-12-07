"""Authored animation/skeleton fixtures; no captured or Valve asset data."""
import importlib.util
import math
from pathlib import Path
import struct
import unittest

spec = importlib.util.spec_from_file_location('animation', Path(__file__).with_name('Inspect-CriesSource1Animation.py'))
a = importlib.util.module_from_spec(spec)
spec.loader.exec_module(a)


def fixture(sectioned=False):
    b = bytearray(8192)
    def put(at, fmt, *values):
        struct.pack_into('<'+fmt, b, at, *values)
    b[:4] = b'IDST'
    for at, val in {4:49, 76:len(b), 156:2, 160:512, 180:1, 184:1024, 188:1, 192:1124}.items():
        put(at, 'I', val)
    for n, name, pos, parent in ((0, b'root\0', (0, 0, 0), -1), (1, b'child\0', (0, 1, 0), 0)):
        at = 512+n*216
        text = 1400+n*16
        b[text:text+len(name)] = name
        put(at, 'Ii', text-at, parent)
        put(at+32, '3f', *pos)
        put(at+44, '4f', 0, 0, 0, 1)
        put(at+72, '6f', .1, .1, .1, .01, .01, .01)
        put(at+96, '12f', 1, 0, 0, 0, 0, 1, 0, -pos[1], 0, 0, 1, 0)
    b[1440:1447] = b'@owned\0'
    put(1024+4, 'IfII', 1440-1024, 30, 0, 3)
    put(1024+56, 'I', 500)
    put(1124+4, 'I', 1440-1124)
    put(1124+56, 'II', 1, 1480-1124)
    put(1124+68, '2I', 1, 1)
    put(1480, 'h', 0)
    put(1524, 'BBh', 1, 4, 0)
    put(1528, '3h', 0, 6, 0)
    put(1534, 'BB2h', 2, 3, 0, 10)
    if sectioned:
        put(1024+16, 'I', 36)
        put(1024+80, '2I', 700, 30)
        for i, value in enumerate((10, 20, 99)):
            relative = 800+i*40
            put(1724+i*8, '2I', 0, relative)
            put(1024+relative, 'BBh3e', 1, 1, 0, value, 1, 0)
    return b


class AnimationTests(unittest.TestCase):
    def test_raw_clip_and_default_bone(self):
        r = a.inspect(fixture(), True)
        clip = r['clips'][0]
        self.assertTrue(clip['decoded'])
        self.assertEqual(r['hierarchyOrder'], [0, 1])
        self.assertEqual(r['sequences'][0]['clipIndices'], (0,))
        self.assertAlmostEqual(clip['poses'][1][1][1], 2)
        self.assertEqual(clip['poses'][2][0], [0, 0, 0, 0, 0, 0, 1])
        self.assertFalse(r['runtimeChanged'])
        self.assertTrue(r['allRawClipsDecoded'])

    def test_hierarchy_skinning_and_bind_pose(self):
        r = a.inspect(fixture(), True)
        bind = [list(b['position'])+list(b['quaternion']) for b in r['bones']]
        for matrix in a.skin_palette(r['bones'], bind):
            for i in range(4):
                for j in range(4):
                    self.assertAlmostEqual(matrix[i][j], 1 if i == j else 0)
        palette = a.skin_palette(r['bones'], r['clips'][0]['poses'][1])
        self.assertAlmostEqual(palette[1][1][3], 1)
        self.assertAlmostEqual(sum(palette[1][1][k]*[0, 1, 0, 1][k] for k in range(4)), 2)
        with self.assertRaises(ValueError):
            a.skin_palette(r['bones'], bind[:1])

    def test_section_boundaries_and_separate_terminal(self):
        clip = a.inspect(fixture(True), True)['clips'][0]
        self.assertTrue(clip['decoded'])
        self.assertEqual([clip['poses'][f][1][0] for f in (0, 29, 30, 34, 35)], [10, 10, 20, 20, 99])
        self.assertEqual(a.section_frame(60, 61, 30), (3, 0))
        self.assertEqual(a.section_frame(30, 31, 30), (2, 0))

    def test_rle_holds_and_rejects_bad_packets(self):
        d = a.Data(struct.pack('<BB2hBBh', 2, 4, -5, 7, 1, 2, 9))
        self.assertEqual(a.rle(d, 0, 6), [-5, 7, 7, 7, 9, 9])
        for raw in (b'\0\1', b'\2\1\0\0', b'\1\0\0\0', b'\1\1'):
            with self.assertRaises(ValueError):
                a.rle(a.Data(raw), 0, 3)

    def test_quaternions(self):
        self.assertEqual(a.packed_quat(a.Data(struct.pack('<3H', 32768, 32768, 16384)), 0, 6), (0, 0, 0, 1))
        bits = sum(1048576<<(k*21) for k in range(3)) | (1<<63)
        self.assertEqual(a.packed_quat(a.Data(bits.to_bytes(8, 'little')), 0, 8), (0, 0, 0, -1))
        q = a.euler_quat((0, 0, math.pi/2))
        self.assertAlmostEqual(q[2], math.sqrt(.5))
        self.assertAlmostEqual(q[3], math.sqrt(.5))
        with self.assertRaises(ValueError):
            a.packed_quat(a.Data(bytes(6)), 0, 6)

    def test_metadata_rejections(self):
        for at, fmt, value in ((4, 'I', 48), (76, 'I', 20), (156, 'I', 129),
                               (516, 'i', 1), (732, 'i', 2),
                               (1024+8, 'f', float('nan')), (1024+16, 'I', 4097),
                               (1124+68, 'I', 0), (1480, 'h', -1)):
            b = fixture()
            struct.pack_into('<'+fmt, b, at, value)
            with self.subTest(at=at), self.assertRaises(ValueError):
                a.inspect(b, True)

    def test_unsupported_clip_never_substitutes_a_default(self):
        for at, fmt, value in ((1024+12, 'I', 4), (1024+52, 'I', 1),
                               (1525, 'B', 16), (1524, 'B', 9), (1526, 'h', -1),
                               (1528, 'h', -1), (1534, 'B', 0)):
            b = fixture()
            struct.pack_into('<'+fmt, b, at, value)
            clip = a.inspect(b, True)['clips'][0]
            with self.subTest(at=at):
                self.assertFalse(clip['decoded'])
                self.assertNotIn('poses', clip)

    def test_external_section_and_missing_section_header(self):
        for at, value in ((1724, 1), (1024+80, 0)):
            b = fixture(True)
            struct.pack_into('<I', b, at, value)
            self.assertFalse(a.inspect(b, True)['clips'][0]['decoded'])


if __name__ == '__main__':
    unittest.main()
