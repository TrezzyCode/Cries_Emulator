"""Owned fixtures for the weapon census aggregator; no renderer, process or game access."""
import importlib.util, json, tempfile
from pathlib import Path

spec = importlib.util.spec_from_file_location('weapon_census', Path(__file__).with_name('Analyze-CriesWeaponCensus.py'))
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)
passed = 0


def check(value):
    global passed
    assert value
    passed += 1


def reject(action):
    try:
        action()
    except ValueError:
        check(True)
        return
    raise AssertionError('Invalid census input accepted')


def digest(ch):
    return ch * 64


def draw(vertex, fragment, count, role=1):
    return dict(vertexSourceSha256=digest(vertex), fragmentSourceSha256=digest(fragment), count=count, role=role, indexed=True)


def capture(root, name, cohorts):
    folder = root / name
    folder.mkdir()
    for i, draws in enumerate(cohorts):
        (folder / ('cohort-%03d.json' % (i + 1))).write_text(json.dumps(dict(draws=draws)), encoding='utf-8')
    return name


with tempfile.TemporaryDirectory(prefix='cries-weapon-census-') as name:
    root = Path(name)
    arm = draw('a', 'b', 23946, 2)
    pistol = draw('c', 'd', 3000)
    rifle = draw('c', 'd', 9000)
    knife = draw('e', 'f', 3939)
    effect = draw('9', '8', 300)
    manifest = dict(schema=1, labels=[
        dict(label='pistol', **{'class': 'pistol'}, captures=[
            capture(root, 'p1', [[arm, pistol]] * 4), capture(root, 'p2', [[arm, pistol, effect]] + [[arm, pistol]] * 3)]),
        dict(label='rifle', **{'class': 'rifle'}, captures=[
            capture(root, 'r1', [[arm, rifle]] * 4), capture(root, 'r2', [[arm, rifle]] * 4)]),
        dict(label='knife', captures=[capture(root, 'k1', [[arm, knife]] * 4), capture(root, 'k2', [[arm, knife]] * 4)]),
    ])
    report = module.analyze(manifest, root)
    rows = {r['label']: r for r in report['labels']}
    check(all(r['identifiable'] for r in report['labels']))
    check([f['indexCount'] for f in rows['pistol']['exclusiveWeaponFamilies']] == [3000])
    check([f['indexCount'] for f in rows['rifle']['exclusiveWeaponFamilies']] == [9000])
    check(rows['pistol']['transientFamilyCount'] == 1)  # the one-frame effect never becomes identity
    check(all(f['role'] == 2 for f in rows['pistol']['armFamilies']) and rows['pistol']['armFamilies'][0]['seenIn'] == ['knife', 'pistol', 'rifle'])
    shared_pair = [p for p in report['weaponShaderPairs'] if p['vertex'] == digest('c')][0]
    check(shared_pair['labels'] == ['pistol', 'rifle'])  # same shader pair, different mesh: per-class key
    check(report['installable'] is False and report['filteringEnabled'] is False and report['replacementEnabled'] is False and report['reviewRequired'])
    check(report['indistinguishableLabelGroups'] == [])

    twin = dict(schema=1, labels=[
        dict(label='a', captures=[capture(root, 'a1', [[pistol]] * 3)]),
        dict(label='b', captures=[capture(root, 'b1', [[pistol]] * 3)])])
    twin_report = module.analyze(twin, root)
    check(twin_report['indistinguishableLabelGroups'] == [['a', 'b']])
    check(not any(r['identifiable'] for r in twin_report['labels']))

    only_arm = dict(schema=1, labels=[dict(label='bare', captures=[capture(root, 'x1', [[arm]] * 3)])])
    check(module.analyze(only_arm, root)['labels'][0]['verdict'] == 'no stable weapon-role draw seen')

    reject(lambda: module.analyze(dict(schema=2, labels=[]), root))
    reject(lambda: module.analyze(dict(schema=1, labels=[dict(label='../x', captures=['p1'])]), root))
    reject(lambda: module.analyze(dict(schema=1, labels=[dict(label='dup', captures=['p1']), dict(label='dup', captures=['p1'])]), root))
    reject(lambda: module.analyze(dict(schema=1, labels=[dict(label='gone', captures=['missing'])]), root))
    bad = dict(draw('c', 'd', 3000), vertexSourceSha256='short')
    reject(lambda: module.analyze(dict(schema=1, labels=[dict(label='bad', captures=[capture(root, 'bad1', [[bad]])])]), root))
    odd = dict(draw('c', 'd', 3000), count=3001)
    reject(lambda: module.analyze(dict(schema=1, labels=[dict(label='odd', captures=[capture(root, 'odd1', [[odd]])])]), root))
    reject(lambda: module.analyze(dict(schema=1, labels=[dict(label='five', captures=['p1'] * 9)]), root))

print(json.dumps(dict(passed=passed, scope='Owned aggregation: exclusivity, transient rejection, shared shader pairs, indistinguishable labels, budgets and malformed input')))
