"""Keep the committed producer and all optional routes in its generator."""
from pathlib import Path
import json, subprocess, sys, tempfile
root=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory(prefix='cries-producer-check-') as folder:
    output=Path(folder)/'producer.c'
    subprocess.run([sys.executable,str(root/'src/Cries.GLProducer/generate_producer.py'),str(output)],check=True,stdout=subprocess.PIPE)
    if output.read_text(encoding='utf-8')!=(root/'src/Cries.GLProducer/producer.c').read_text(encoding='utf-8'):
        raise SystemExit('Producer differs from generator; update templates and regenerate instead of editing generated C.')
print(json.dumps(dict(producerGeneratorMatches=True,optionalRoutesRetained=True,runtimeInstalled=False)))
