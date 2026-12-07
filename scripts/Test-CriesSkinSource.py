"""Authored binary fixtures for the offline inspector; no game/Valve assets."""
import binascii
import importlib.util
import json
from pathlib import Path
import struct
import unittest

spec = importlib.util.spec_from_file_location('skin_source', Path(__file__).with_name('Inspect-CriesSkinSource.py'))
m = importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)


def vtf(fmt=15):
    b = bytearray(88)
    struct.pack_into('<4sIIIHHIH', b, 0, b'VTF\0', 7, 4, 88, 4, 4, 0, 1)
    struct.pack_into('<I', b, 52, fmt)
    b[56] = 1
    struct.pack_into('<H', b, 63, 1)
    struct.pack_into('<I', b, 68, 1)
    struct.pack_into('<II', b, 80, 0x30, 88)
    # Fully zero alpha, fully red RGB: alpha must not erase RGB on decode.
    return bytes(b) + bytes(8) + struct.pack('<HHI', 0xf800, 0, 0)


def vpk(payload):
    tree = b'vtf\0materials\0test\0' + struct.pack('<IHHIIH', binascii.crc32(payload) & 0xffffffff, 0, 0x7fff, 0, len(payload), 0xffff) + b'\0\0\0'
    return struct.pack('<7I', 0x55aa1234, 2, len(tree), len(payload), 0, 0, 0) + tree + payload


def glb(change=None):
    binary = struct.pack('<9f6f3H', 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 1, 2) + b'\0\0'
    j = dict(asset=dict(version='2.0'), buffers=[dict(byteLength=len(binary))],
             bufferViews=[dict(buffer=0, byteOffset=0, byteLength=36), dict(buffer=0, byteOffset=36, byteLength=24), dict(buffer=0, byteOffset=60, byteLength=6)],
             accessors=[dict(bufferView=0, componentType=5126, count=3, type='VEC3'), dict(bufferView=1, componentType=5126, count=3, type='VEC2'), dict(bufferView=2, componentType=5123, count=3, type='SCALAR')],
             meshes=[dict(primitives=[dict(attributes=dict(POSITION=0, TEXCOORD_0=1), indices=2)])])
    if change:
        change(j)
    text = json.dumps(j).encode()
    text += b' ' * (-len(text) % 4)
    chunks = struct.pack('<II', len(text), 0x4e4f534a) + text + struct.pack('<II', len(binary), 0x004e4942) + binary
    return struct.pack('<4sII', b'glTF', 2, 12 + len(chunks)) + chunks


class SourceInspection(unittest.TestCase):
    def test_vpk_resource_and_crc(self):
        payload = vtf()
        self.assertEqual(m.vpk_entry(vpk(payload), 'materials/test.vtf'), payload)
        bad = bytearray(vpk(payload)); bad[-1] ^= 1
        with self.assertRaises(ValueError):
            m.vpk_entry(bytes(bad), 'materials/test.vtf')

    def test_vpk_missing_and_truncated(self):
        for data, target in [(vpk(vtf()), 'materials/missing.vtf'), (vpk(vtf())[:-4], 'materials/test.vtf')]:
            with self.assertRaises(ValueError):
                m.vpk_entry(data, target)

    def test_bc3_rgb_retained_under_zero_alpha(self):
        image, info = m.decode_vtf(vtf())
        self.assertEqual(image.getpixel((0, 0)), (255, 0, 0, 0))
        self.assertEqual(info['alphaRange'], [0, 0])

    def test_bc2_decoder(self):
        b = vtf(14)[:88] + b'\xff' * 8 + struct.pack('<HHI', 31, 0, 0)
        image, _ = m.decode_vtf(b)
        self.assertEqual(image.getpixel((3, 3)), (0, 0, 255, 255))

    def test_vtf_rejects_unknown_or_overrun(self):
        for data in (vtf(0), vtf()[:-1]):
            with self.assertRaises(ValueError):
                m.decode_vtf(data)
        b = bytearray(vtf()); b[56] = 2
        with self.assertRaises(ValueError):
            m.decode_vtf(bytes(b))

    def test_static_glb_uv(self):
        image, info = m.glb_uv(glb())
        self.assertEqual(info['vertices'], 3)
        self.assertEqual(info['triangles'], 1)
        self.assertEqual(info['uvExtent'], [0, 0, 1, 1])
        self.assertEqual(image.getpixel((0, 0)), (136, 188, 218))

    def test_glb_rejects_rig_external_and_bad_accessor(self):
        changes = [lambda j: j.update(skins=[{}]), lambda j: j['buffers'][0].update(uri='https://example.invalid/a.bin'),
                   lambda j: j['meshes'][0]['primitives'][0]['attributes'].update(TEXCOORD_0=-1),
                   lambda j: j['accessors'][1].update(count=100000),
                   lambda j: j['bufferViews'][1].update(byteLength=8)]
        for change in changes:
            with self.subTest(change=change):
                with self.assertRaises(ValueError):
                    m.glb_uv(glb(change))


if __name__ == '__main__':
    unittest.main()
