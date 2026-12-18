"""Compare an extracted portable test folder with its release ZIP, without unpacking it again."""
import hashlib
import sys
from pathlib import Path, PurePosixPath
from zipfile import ZipFile


def digest(stream):
    return hashlib.file_digest(stream, 'sha256').hexdigest()


def verify(archive, folder):
    root = folder.resolve(strict=True)
    with archive.open('rb') as f:
        print(archive.name, 'Bytes ' + str(archive.stat().st_size), 'SHA256 ' + digest(f), sep='\n')
    files = set()
    with ZipFile(archive) as release:
        for member in release.infolist():
            path = PurePosixPath(member.filename.replace('\\', '/'))
            assert path.parts[0] == 'Windows' and '..' not in path.parts
            if member.is_dir():
                continue
            assert path not in files and path.suffix.lower() not in ('.log', '.sav', '.pdb', '.msi')
            assert path.name not in ('Room.txt', 'Name.txt', 'Peer.txt', 'vc_redist.x64.exe')
            assert 'Redist' not in path.parts
            files.add(path)
            target = (root / path).resolve(strict=True)
            assert target.is_relative_to(root)
            with release.open(member) as packed, target.open('rb') as extracted:
                assert digest(packed) == digest(extracted), path
    assert PurePosixPath('Windows/Sillage.exe') in files
    names = {p.name.lower() for p in files}
    assert {'msvcp140.dll', 'msvcp140_1.dll', 'vcruntime140.dll', 'vcruntime140_1.dll',
            'eossdk-win64-shipping.dll', 'sillage-win64-shipping.exe', 'coop.txt', 'lire-moi.txt'} <= names
    count = sum(path.suffix.lower() == '.dll' for path in files)
    print(f'PASS {len(files)} extracted files, including {count} DLLs, match ZIP byte for byte (SHA256).')


if __name__ == '__main__':
    if not __debug__:
        raise RuntimeError('Assertions required')
    verify(Path(sys.argv[1]), Path(sys.argv[2]))
