"""Run after make, on the target graphics card. Compare the same 80 walkers."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[2]
output = root / 'build/people/bench'


def shots():
    for name, motion, actor, skin in [('original', 0, 0, 0), ('gpu', 0, 0, 1), ('recorded', 1, 0, 1),
                                      ('rigCPU', 1, 4, 0), ('rocketbox', 1, 4, 1)]:
        yield (f'play {name} 1920 1080 13 409 0 -16 0 13 60 0:free 0:hide 0:skin={skin} 0:motion={motion} '
               f'0:lineup=cast,0,80,420,-16,180,.15,1,0,0 0:rocket=0,1,{actor},10 '
               '0.1:date=2026,7,15,13 0-14:clear=90 0-14:stroll=1.36,0,11.5,7.4,1.0,53 '
               '5-13:bench=0,1')


def report(log):
    rows = [json.loads(line[6:]) for line in log.splitlines() if line.startswith('bench ')]
    if ('recorded walks unavailable' in log or 'rocket: 80 of 80 adults' not in log or
            len(rows) != 5 or not all(r['n'] for r in rows) or
            rows[-1].get('skin', {}).get('rocket') != 80 or rows[2]['skin']['draws'] < 80):
        sys.exit('Incomplete crowd comparison. See ' + str(output / 'game.log'))
    print('Times in ms. CPU people includes other pedestrians. Body calls include shadow passes.')
    print('take       frames   p50    p95  CPU p50  GPU p50  CPU people mean   body calls   main body kTris    sent KiB  pose KiB  new mesh KiB')
    for r in rows:
        people = r['parts'].get('draw: people', [0])[0]
        print(f"{r['name']:10} {r['n']:6} {r['all'][0]:6.2f} {r['all'][1]:6.2f} {r['cpu'][0]:8.2f} "
              f"{r['card'][0]:8.2f} {people:16.3f} {r['bodyCalls']:12.2f} {r['main']['people']:17}"
              f" {r['sent']:11} {r['skin']['poseBytes']/1024:9.1f} {r['skin']['newMeshBytes']/1024:13.1f}")
    if not any(r['card'][0] for r in rows):
        print('No GPU timing available from this driver.')


def main(binary):
    output.mkdir(parents=True, exist_ok=True)
    script = output / 'crowd.list'
    script.write_text('\n'.join(shots()) + '\n')
    with tempfile.TemporaryDirectory(dir=output) as saves:
        env = dict(os.environ, GRIDLOCK_SHOTS=str(script), GRIDLOCK_SAVES=saves,
                   GRIDLOCK_CITY='london-on', GRIDLOCK_MOTION='1')
        run = subprocess.run([binary], cwd=root, env=env, stderr=subprocess.PIPE, text=True)
        (output / 'game.log').write_text(run.stderr)
        run.check_returncode()
        for still in Path(saves).glob('*.ppm'):
            still.replace(output / still.name)
        report(run.stderr)
        print('Log, script and final frames in', output)


if __name__ == '__main__':
    main(Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else root / 'forest-city')
