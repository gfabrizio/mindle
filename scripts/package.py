"""Build and verify local reader packages. Never touch a mounted device."""
from hashlib import sha256
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile


def package(target, app, launchers):
    archive = Path(f'build/mindle-{target}.zip')
    executable = f'mindle-{target}'
    files = {
        f'build/{executable}': app + executable,
        **launchers,
        '.local/FBInk/LICENSE': app + 'licenses/FBInk.txt',
        '.local/FBInk/CREDITS': app + 'licenses/FBInk-credits.txt',
        '.local/FBInk/qimagescale/QIMAGETRANSFORM_LICENSE.txt': app + 'licenses/Qt.txt',
        'vendor/stb_truetype.h': app + 'licenses/stb_truetype.h',
    }
    if target == 'kobo':
        files['.local/FBInk/i2c-tools/COPYING.LGPL'] = app + 'licenses/i2c.txt'
    for name in ('Lora.ttf', 'Mono.ttf', 'OFL.txt', 'Mono-OFL.txt'):
        files['assets/' + name] = app + 'assets/' + name
    with ZipFile(archive, 'w', ZIP_DEFLATED) as bundle:
        for source, dest in files.items():
            bundle.write(source, dest)
    with ZipFile(archive) as bundle:
        assert bundle.testzip() is None
        for source, dest in files.items():
            assert bundle.read(dest) == Path(source).read_bytes()
        binary = bundle.read(app + executable)
        assert binary.startswith(b'\x7fELF\x01\x01') and binary[18:20] == b'\x28\x00'
    checksum = sha256(archive.read_bytes()).hexdigest()
    archive.with_suffix('.zip.sha256').write_text(f'{checksum}  {archive.name}\n')
    print(f'Checked {len(files)} files in {archive}')


package('kobo', '.adds/mindle/', {
    'packaging/kobo.sh': '.adds/mindle/start.sh',
    'packaging/nickelmenu': '.adds/nm/mindle',
})
package('kindle', 'mindle/', {'packaging/kindle.sh': 'documents/Mindle.sh'})
