"""Exercise the version filter on two disposable builds with the same version."""
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest import TestCase, main
from unittest.mock import patch
import MotionEvidence as evidence


class EvidenceTest(TestCase):
    def test_camera(self):
        from MotionMatrix import traces
        with TemporaryDirectory() as tmp:
            takes=[]
            expected={}
            for i,(key,kind,view,quality,combat) in enumerate((
               ('combat','sample','Game',2,1), ('profile','actions','Profile',2,0),
               ('combat_profile','sample','Profile',2,1), ('timeline','combat','Game',2,1),
               ('combat_low','sample','Game',0,1), ('actions','actions','Game',2,0),
               ('batch','full','Game',2,0))):
                mode='Batch' if key in ('actions','timeline','batch') else 'Single'
                folder=Path(tmp)/f'{i}-{mode}-{view}-Q{quality}'
                folder.mkdir()
                log=folder/'H7-Current.log'
                log.write_text(f'MOTION quality={quality} combat={combat} capture=1\n'
                               'PASS Motion fixtures rendered\nDONE failed=0\n')
                log.with_suffix('.csv').write_text('kind,id,actor\nmodel,7,4294967296\n')
                takes.append((folder,kind))
                expected['H7',key]=log
            for order in (takes,list(reversed(takes))):
                found,_,_=traces(order)
                self.assertEqual({key:row[0] for key,row in found.items()},expected)

    def test_replay_seal(self):
        with TemporaryDirectory() as tmp, redirect_stdout(StringIO()):
            local=Path(tmp)
            case=local/'rec'/'07'
            profile=case/'Saved/BancEssai/InputProof'
            profile.mkdir(parents=True)
            for name in ('Input.tsv','Offers.tsv','Expected.txt'):
                (case/name).write_text(name)
            for name in ('Input.tsv','run.log','hero.skin','victory.png'):
                (profile/name).write_text(name)
            def seal(stamp=None):
                evidence.replays(local/'Windows',case.parent,[7],stamp)
            with patch.multiple(evidence,LOCAL=local,build_id=lambda w:'first'):
                with self.assertRaisesRegex(ValueError,'modifiés'):
                    seal('new')
                seal('first')
                seal()
                with self.assertRaises(FileExistsError):
                    seal('first')
                for name in ('hero.skin','run.log','victory.png','Input.tsv'):
                    (profile/name).write_bytes(b'other')
                    with self.assertRaises(ValueError):seal()
                    (profile/name).write_text(name)
                seal()
            with patch.multiple(evidence,LOCAL=local,build_id=lambda w:'second'):
                with self.assertRaisesRegex(ValueError,'différente'):
                    seal()

    def test_same_version(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            captures = root/'A191'
            build = root/'Game'
            first = captures/'Motion'/'first'
            other = captures/'Motion'/'other'
            peer = captures/'Coop'/'peer'
            missing = captures/'Motion'/'editor'
            paks = build/'Sillage/Content/Paks'
            engine = build/'Sillage/Binaries/Win64'
            for folder in [first, other, peer, missing, paks, engine, root/'Config', root/'Art/Heroes']:
                folder.mkdir(parents=True)
            (root/'Config/DefaultGame.ini').write_text('ProjectVersion=2.0.0-alpha.21\n')
            (root/'Art/Heroes/Unreal.json').write_text('{}')
            (engine/'Sillage-Win64-Shipping.exe').write_bytes(b'body')
            (build/'Sillage.exe').write_bytes(b'launcher')
            (paks/'Sillage-Windows.pak').write_bytes(b'content')
            bank = paks/'Sillage-Windows.ucas'
            with patch.multiple(evidence,ROOT=root,LOCAL=root,CAPTURES=captures,
                                sources=lambda: {'bank':'original'}), redirect_stdout(StringIO()):
                version = evidence.current()[0]
                bank.write_bytes(b'previous')
                evidence.record(build,other,version,'full')
                bank.write_bytes(b'tested')
                sample=first/'H2-Current.skin'
                sample.write_bytes(b'original')
                evidence.record(build,first,version,'full')
                evidence.record(build,peer,version,'coop')
                self.assertFalse(evidence.selected()[1])
                evidence.select(build)
                self.assertEqual(set(evidence.selected()[1]),{(first,'full'),(peer,'coop')})
                with patch.object(evidence,'sources',return_value={'bank':'new'}):
                    with self.assertRaisesRegex(ValueError,'rendu'):
                        evidence.selected()
                with self.assertRaises(FileExistsError):
                    evidence.record(build,first,version,'full')
                sample.write_bytes(b'replaced')
                with self.assertRaisesRegex(ValueError,'modifiée'):
                    evidence.selected()
                with self.assertRaisesRegex(ValueError,'modifiée'):
                    evidence.select(build)
                sample.write_bytes(b'original')
                (first/evidence.RECEIPT).write_bytes((other/evidence.RECEIPT).read_bytes())
                with self.assertRaisesRegex(ValueError,'livraison'):
                    evidence.selected()


if __name__=='__main__':
    main()
