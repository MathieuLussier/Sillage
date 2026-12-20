"""Adversarial fixtures for the material rows recorded during full runs."""
from pathlib import Path
from tempfile import TemporaryDirectory
import contextlib
import io
import unittest
from unittest.mock import patch

import numpy as np
import HeroPlayback as playback


class Palette(unittest.TestCase):
    def setUp(self):
        self.base = TemporaryDirectory()
        self.addCleanup(self.base.cleanup)
        self.root = Path(self.base.name)
        self.input = self.root/'00/Saved/BancEssai/InputProof'
        self.input.mkdir(parents=True)
        self.log = 'PASS Full input replay\nARRIVAL 151 rest\nPALETTE hero=0 rows=150 unseen=0 ending=1\n'
        (self.input/'run.log').write_text(self.log,encoding='utf8')
        self.data = np.zeros((150,12+3*5,4),dtype='<f4')
        self.data[:,0] = [2103,0,0,5]
        self.data[:,0,1] = np.arange(1,151)
        self.data[:,1:4,:3] = np.eye(3)*100
        self.data[:,5,0] = self.data[:,8,0] = 1
        self.data[70,4,1] = 1
        self.data[70,5,3] = 9
        self.data[70,8,3] = .5
        self.data[70,8,0] = .5
        self.data[:,11,3] = 3
        self.names = ['hand.L','hand.R','head','foot.L','foot.R']
        self.pivots = np.array([[0,0,0,1.]]*5)
        self.soles = np.array([[[0,0,0,1],[.3,0,0,1.]]]*2)

    def read(self):
        self.data.tofile(self.input/'hero.skin')
        with patch.object(playback,'body',return_value=(self.names,self.pivots)), \
             patch.object(playback,'soles',return_value=self.soles), \
             contextlib.redirect_stdout(io.StringIO()):
            result = playback.report(self.root,[0],check=True)
        return {row[2]:row for row in result}

    def test_world_lock_while_travelling(self):
        self.data[60:,11,0] = .25
        self.data[60:,21,3] = self.data[60:,24,3] = -25
        result = self.read()
        self.assertAlmostEqual(result['Appui D'][8],0)
        self.assertAlmostEqual(result['Appui G'][8],0)
        self.assertAlmostEqual(result['Chevilles hors translation'][8],250)
        self.assertEqual(result['Départ sans préparation'][3],1)

    def test_foot_slip(self):
        self.data[60:,21,3] = .02
        with self.assertRaisesRegex(ValueError,'Appui G'):
            self.read()

    def test_toe_rotates_about_fixed_heel(self):
        self.data[60:,24:27,:3] = 100*np.array([[-1,1,0],[-1,-1,0],[0,0,0]])
        with self.assertRaisesRegex(ValueError,'Appui D'):
            self.read()

    def test_reset_cannot_mask_the_next_step(self):
        self.data[60,11,3] = 7
        self.data[60:,11,1] = 10
        checked=self.read()
        self.assertEqual(checked['Appui D'][3],148)
        self.assertEqual(checked['Recalage D'][3],1)
        self.assertEqual(checked['Recalage D'][8],10000)
        self.data[61:,11,1] += .01
        with self.assertRaisesRegex(ValueError,'pas 62'):
            self.read()

    def test_missing_pose_invalid_weight_or_wrong_contact(self):
        for i,j,x in ((0,1,0),(0,0,2121),(0,3,3),(5,3,8),(8,0,.02),(11,3,9),(4,2,float('nan'))):
            with self.subTest(i=i,j=j):
                old = self.data[70,i,j]
                self.data[70,i,j] = x
                with self.assertRaises(AssertionError):
                    self.read()
                self.data[70,i,j] = old

    def suspension(self):
        # Two display frames share step 61. The boot can become airborne,
        # move a metre and take a new contact before step 62.
        self.data=np.concatenate([self.data[:61],self.data[60:61],self.data[60:61],self.data[61:]])
        new=np.zeros((len(self.data),1,4),dtype='<f4')
        new[:,0,0]=np.arange(31,31+len(new))
        new[:,0,1]=np.arange(25,25+len(new))
        new[61:63,0,2]=1
        self.data=np.concatenate((self.data[:,:12],new,self.data[:,12:]),axis=1)
        self.data[:,0,0]=2104
        self.data[61:63,11,3]=1
        self.data[62:,25,3]=100
        self.log+='DISPLAYS extra=2 hidden=0\n'
        (self.input/'run.log').write_text(self.log,encoding='utf8')

    def test_frames_inside_one_tick(self):
        self.suspension()
        result=self.read()
        self.assertEqual(result['Appui D'][3],148)
        self.assertEqual(result['Appui G'][3],151)
        self.assertEqual(result['Images en suspension'][3],2)
        self.assertEqual(result['Poignets'][3],149)
        self.assertEqual(result['Poignets par image'][3],151)
        self.assertEqual(result['Départ sans préparation'][3],1)
        self.data[61:63,11,3]=3
        with self.assertRaisesRegex(ValueError,'Appui D au pas 61'):
            self.read()

    def test_bad_display_number_and_duplicate_command(self):
        self.suspension()
        for j,x in ((0,93),(1,0),(2,0),(3,-.01)):
            with self.subTest(j=j):
                old=self.data[61,12,j]
                self.data[61,12,j]=x
                with self.assertRaises(AssertionError):
                    self.read()
                self.data[61,12,j]=old

    def test_preview_fades_until_the_next_contact(self):
        self.suspension()
        self.data[69,4,0]=.8
        self.data[69:72,12,3]=[.8,.5,.3]
        self.assertEqual(self.read()['Reprise pendant le relâchement'][3],1)
        for k,x in ((69,.9),(70,.2),(72,.1)):
            old=self.data[k,12,3]
            self.data[k,12,3]=x
            with self.assertRaises(AssertionError):
                self.read()
            self.data[k,12,3]=old

    def test_missing_world_receipt(self):
        self.data = np.delete(self.data,11,axis=1)
        self.data[:,0,0] = 2102
        with self.assertRaisesRegex(ValueError,'sans coordonnées'):
            self.read()


if __name__=='__main__':
    unittest.main()
