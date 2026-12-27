"""Exercise each packaged launcher using a temporary directory and a mock binary."""
from pathlib import Path
import subprocess
import tempfile
from zipfile import ZipFile


def check(target, mount, folder, script):
    with ZipFile(f'build/mindle-{target}.zip') as archive, tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        archive.extractall(root)
        app = root / folder
        launcher = root / script
        launcher.write_text(launcher.read_text().replace(mount, directory)
                            .replace('/tmp/mindle.', directory + '/mindle.'))
        (app / f'mindle-{target}').write_text(
            '#!/bin/sh\nset -eu\ntest "$1" = --touch\ntest -s assets/Mono.ttf\n'
            'test -s assets/Lora.ttf\necho ready\n')
        if target == 'kobo':
            menu = (root / '.adds/nm/mindle').read_text().splitlines()
            assert len(menu) == 1 and menu[0].endswith('/.adds/mindle/start.sh')
        subprocess.run(['/bin/sh', launcher], check=True, timeout=6)
        assert (app / 'last-run.log').read_text().strip() == 'ready'
        assert not list(root.glob('mindle.*'))
    print(f'{target} launcher and cleanup passed with a mock binary')


check('kobo', '/mnt/onboard', '.adds/mindle', '.adds/mindle/start.sh')
check('kindle', '/mnt/us', 'mindle', 'documents/Mindle.sh')
