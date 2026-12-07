"""Authored small binary fixtures only; no third-party/game assets."""
import importlib.util
import binascii
import contextlib
import io
import json
from pathlib import Path
import struct
import tempfile
from types import SimpleNamespace
import unittest

spec = importlib.util.spec_from_file_location('source_mesh', Path(__file__).with_name('Inspect-CriesSource1Mesh.py'))
reader = importlib.util.module_from_spec(spec)
spec.loader.exec_module(reader)
fixture_spec = importlib.util.spec_from_file_location('source_fixtures', Path(__file__).with_name('Test-CriesSkinSource.py'))
source_fixtures = importlib.util.module_from_spec(fixture_spec)
fixture_spec.loader.exec_module(source_fixtures)


def archive(entries):
    grouped, payload = {}, bytearray()
    for path, value in entries.items():
        p = Path(path)
        grouped.setdefault(p.suffix[1:], {}).setdefault(p.parent.as_posix(), []).append((p.stem, value))
    tree = bytearray()
    for ext, dirs in grouped.items():
        tree.extend(ext.encode()+b'\0')
        for directory, files in dirs.items():
            tree.extend(directory.encode()+b'\0')
            for name, value in files:
                tree.extend(name.encode()+b'\0'+struct.pack('<IHHIIH', binascii.crc32(value)&0xffffffff,
                                                         0, 0x7fff, len(payload), len(value), 0xffff))
                payload.extend(value)
            tree.extend(b'\0')
        tree.extend(b'\0')
    tree.extend(b'\0')
    return struct.pack('<7I', 0x55aa1234, 2, len(tree), len(payload), 0, 0, 0)+tree+payload


def fixture():
    mdl = bytearray(1536)
    def u(at, value):
        struct.pack_into('<I', mdl, at, value)
    mdl[:4] = b'IDST'
    for at, value in {4:49, 8:42, 76:1536, 156:1, 204:2, 208:256, 212:1, 216:384,
                      220:2, 224:1, 228:416, 232:2, 236:432}.items():
        u(at, value)
    for at, target, text in ((256, 1100, b'hands\0'), (320, 1110, b'rifle\0')):
        u(at, target-at)
        mdl[target:target+len(text)] = text
    u(384, 1120)
    mdl[1120:1132] = b'models/test\0'
    # Avoid variable-length bytearray assignment changing file length.
    u(76, len(mdl))
    struct.pack_into('<2H', mdl, 416, 0, 1)
    for body, model, mesh, first, material in ((432, 480, 800, 0, 0), (448, 628, 916, 3, 1)):
        u(body+4, 1)
        u(body+12, model-body)
        for at, val in {72:1, 76:mesh-model, 80:3, 84:first*48}.items():
            u(model+at, val)
        u(mesh, material)
        u(mesh+8, 3)
    vvd = bytearray(64+6*48)
    vvd[:4] = b'IDSV'
    for at, value in {4:4, 8:42, 12:1, 16:6, 52:64, 56:64}.items():
        struct.pack_into('<I', vvd, at, value)
    for n in range(6):
        xyz = ((0, 0, 0), (1, 0, 0), (0, 1, 0))[n%3]
        uv = ((0, 0), (1, 0), (0, 1))[n%3]
        struct.pack_into('<3f4B8f', vvd, 64+n*48, 1, 0, 0, 0, 0, 0, 1, *xyz, 0, 0, 1, *uv)
    vtx = bytearray(288)
    struct.pack_into('<IIHH6I', vtx, 0, 7, 24, 3, 3, 3, 42, 1, 280, 2, 36)
    for body, model, lod, mesh, group, strip, vertices, indices in (
            (36, 52, 68, 92, 110, 160, 214, 268), (44, 60, 80, 101, 135, 187, 241, 274)):
        struct.pack_into('<2I', vtx, body, 1, model-body)
        struct.pack_into('<2I', vtx, model, 1, lod-model)
        struct.pack_into('<2If', vtx, lod, 1, mesh-lod, 0)
        struct.pack_into('<2IB', vtx, mesh, 1, group-mesh, 0)
        struct.pack_into('<6IB', vtx, group, 3, vertices-group, 3, indices-group, 1, strip-group, 2)
        struct.pack_into('<4IHBII', vtx, strip, 3, 0, 3, 0, 1, 1, 0, 0)
        for i in range(3):
            struct.pack_into('<H', vtx, vertices+i*9+4, i)
        struct.pack_into('<3H', vtx, indices, 0, 1, 2)
    return mdl, vvd, vtx


class SourceMeshTests(unittest.TestCase):
    def test_material_subset(self):
        parts, meta = reader.mesh(*fixture(), 'rifle')
        self.assertEqual(len(parts), 1)
        self.assertEqual(parts[0]['body'], 1)
        self.assertEqual(parts[0]['indices'], [0, 1, 2])
        self.assertEqual(parts[0]['vertices'][1]['uv'], (1, 0))
        self.assertEqual(meta['materialSearchDirectories'], ['models/test'])

    def test_unknown_material(self):
        with self.assertRaises(ValueError):
            reader.mesh(*fixture(), 'absent')

    def test_mutations(self):
        # Each malformed field is in the selected mesh or its owning tables.
        changes = ((0, 8, 'I', 43), (1, 8, 'I', 43), (2, 16, 'I', 43),
                   (0, 4, 'I', 48), (1, 4, 'I', 3), (2, 0, 'I', 6),
                   (1, 48, 'I', 1), (1, 12, 'I', 2), (2, 20, 'I', 2),
                   (1, 56, 'I', 32),
                   (0, 76, 'I', 100), (0, 916+8, 'I', 65537),
                   (0, 628+84, 'I', 145), (0, 628+84, 'I', 100000),
                   (2, 241+4, 'H', 3), (2, 274, 'H', 3),
                   (2, 187+18, 'B', 2), (2, 187, 'I', 6),
                   (1, 64+3*48, 'f', float('nan')),
                   (1, 64+3*48+12, 'B', 1),
                   (1, 64+3*48+15, 'B', 4),
                   (1, 64+3*48+16, 'f', float('inf')),
                   (0, 220, 'I', 0), (2, 280, 'I', 1),
                   (2, 44, 'I', 2), (2, 28, 'I', 1),
                   (2, 135+16, 'I', 129), (0, 916, 'I', 2))
        for file_id, at, fmt, value in changes:
            with self.subTest(file=file_id, at=at):
                files = fixture()
                struct.pack_into('<'+fmt, files[file_id], at, value)
                with self.assertRaises(ValueError):
                    reader.mesh(*files, 'rifle')

    def test_truncated_inputs(self):
        for i in range(3):
            files = list(fixture())
            files[i] = files[i][:30]
            with self.subTest(file=i), self.assertRaises(ValueError):
                reader.mesh(*files, 'rifle')

    def test_texture_reference(self):
        self.assertEqual(reader.base_texture(b'// ignored\n"$basetexture" "a\\b"'), 'materials/a/b.vtf')
        for value in (b'', b'"$basetexture" "../x"', b'"$basetexture" "/x"',
                      b'"$basetexture" "a" "$basetexture" "b"'):
            with self.assertRaises(ValueError):
                reader.base_texture(value)

    def test_owned_archive_to_private_export(self):
        mdl, vvd, vtx = fixture()
        with tempfile.TemporaryDirectory(prefix='CriesOwnedSourceMesh-') as folder:
            root = Path(folder).resolve()
            self.assertEqual(root.parent, Path(tempfile.gettempdir()).resolve())
            base, skin, output = root/'base.vpk', root/'skin.vpk', root/'out'
            base.write_bytes(archive({'models/test.mdl':mdl, 'models/test.vvd':vvd, 'models/test.dx90.vtx':vtx}))
            # Case-normalized model path must still select an exact, CRC-checked VPK entry.
            vmt = 'materials/Models/Test/rifle.vmt'
            skin.write_bytes(archive({vmt:b'"$basetexture" "test"', 'materials/test.vtf':source_fixtures.vtf()}))
            args = SimpleNamespace(base_vpk=base, skin_vpk=skin, model_entry='models/test.mdl',
                                   material='rifle', vmt_entry=vmt, output=output)
            with contextlib.redirect_stdout(io.StringIO()):
                reader.run(args)
            report = json.loads((output/'inspection.json').read_text())
            self.assertEqual((report['selectedMeshes'], report['vertices'], report['triangles']), (1, 3, 1))
            self.assertFalse(report['runtimeChanged'] or report['deployable'])
            self.assertEqual(reader.Image.open(output/'base-color.png').getpixel((0, 0)), (255, 0, 0))
            self.assertEqual((output/'part-01.obj').read_text().count('\nf '), 1)
            with self.assertRaises(ValueError):
                reader.run(args)


if __name__ == '__main__':
    unittest.main()
