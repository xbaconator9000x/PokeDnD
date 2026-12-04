"""Package verified native captures for review; never synthesize game frames."""
import argparse
import csv
import hashlib
import json
import subprocess
from pathlib import Path
from validate_native_lcd import validate


def package(root, revision):
    if len(revision) != 40 or any(c not in '0123456789abcdef' for c in revision):
        raise ValueError('a full source commit SHA is required')
    report = {'source_commit': revision, 'kind': 'native mGBA screenshot slideshow',
              'limitation': 'Checkpoints are not continuous video or independent gameplay acceptance.',
              'scenarios': []}
    output = root / 'demo-preview'
    output.mkdir(exist_ok=True)
    for folder, outcome in [('natural', 'standard'), ('natural-victory', 'victory'), ('natural-defeat', 'defeat')]:
        directory = root / folder
        validate(directory, outcome)
        with (directory / 'lcd-transition-manifest.csv').open(newline='') as stream:
            frames = [directory / row['capture'] for row in csv.DictReader(stream)]
        # Keep chronological verified checkpoint order. Enlargement uses nearest
        # neighbour sampling so actual pixel art remains legible.
        dest = output / (outcome + '.gif')
        subprocess.run(['convert', '-delay', '150', *map(str, frames),
                        '-filter', 'point', '-resize', '720x480', '-loop', '0', str(dest)], check=True)
        report['scenarios'].append({'outcome': outcome, 'preview': dest.name,
            'frames': [{'capture': str(p.relative_to(root)),
                        'sha256': hashlib.sha256(p.read_bytes()).hexdigest()} for p in frames]})
    (output / 'provenance.json').write_text(json.dumps(report, indent=2) + '\n')
    (output / 'README.txt').write_text(
        'Native Emerald mGBA checkpoint previews\nSource: ' + revision + '\n'
        'standard.gif: encounter, retreat, field return\n'
        'victory.gif and defeat.gif: encounter, acknowledged result, field return\n'
        'These are screenshot slideshows, not continuous recordings. Original PNGs and\n'
        'runtime probes remain in the parent evidence directories. See provenance.json.\n')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('evidence', type=Path)
    parser.add_argument('--revision', required=True)
    args = parser.parse_args()
    package(args.evidence, args.revision)
