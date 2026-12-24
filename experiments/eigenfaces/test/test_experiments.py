# -*- coding: utf-8 -*-
'''
	From the experiments folder: python3 -m unittest eigenfaces.test.test_experiments
'''
import contextlib
import io
import os
import tempfile
import unittest

import numpy as np
from PIL import Image

from eigenfaces import config,experiments,imglib,mathlib,misc


def quietly(f):
	with contextlib.redirect_stdout(io.StringIO()):
		return f()


class TestPowerMethod(unittest.TestCase):

	def test_power_method(self):
		vector,value = mathlib.find_heigen( np.array([[2.0,1.0],[1.0,2.0]]) )
		self.assertAlmostEqual(value,3)
		np.testing.assert_allclose(vector[:,0],[1,1],atol=1e-9)


class TestExperiments(unittest.TestCase):

	def test_my_database(self):
		'''Images 1 to 4 are the database, and have to be recognized as themselves'''
		X = misc.create_image_database("%s/samples/my_database" % (config.DATASET_PATH,),4)
		Y = misc.create_image_database("%s/samples/my_database" % (config.DATASET_PATH,),6)
		self.assertEqual((X.shape,Y.shape),((8300,4),(8300,6)))
		Px,Py = mathlib.run_PCA(X,Y)
		for i in range(4):
			self.assertEqual(experiments.Experiment().closest(Px,Py[:,i])[0],i)

		#Of the two new images, one is mistaken: 4 images are a very small database
		e = quietly(lambda: experiments.Experiment1().setup().run())
		self.assertAlmostEqual(e.rate,5/6.0)

	def test_unknown_people(self):
		'''Experiment3 on a drawn database with the structure of the AT&T one'''
		rnd = np.random.RandomState(2)
		before,before_path = os.getcwd(),config.DATASET_PATH
		with tempfile.TemporaryDirectory() as folder:
			for p in range(1,41):
				os.makedirs("%s/att_faces/s%d" % (folder,p))
				person = np.kron(rnd.randint(40,216,(14,23)),np.ones((8,4)))
				for k in range(1,11):
					pixels = np.clip(person+rnd.normal(0,15,person.shape),0,255).astype(np.uint8)
					Image.fromarray(pixels).save("%s/att_faces/s%d/%d.pgm" % (folder,p,k))
			try:
				os.chdir(folder)	#The figure is saved in the current folder
				config.DATASET_PATH = folder
				e = quietly(lambda: experiments.Experiment3().setup().run())
				with Image.open("saida.png") as figure:
					self.assertEqual(figure.size[0],2*92+4*20+135)
				rate = quietly(lambda: self.run_experiment2())
			finally:
				os.chdir(before)
				config.DATASET_PATH = before_path

		used = set(m["image_name"] for m in e.metadb)
		calibration = set(r["test_image"] for r in e.calibration)
		tests = set(r["test_image"] for r in e.rtcl)
		self.assertFalse(used&calibration or used&tests or calibration&tests)
		self.assertEqual((e.right_db,e.right_uk),(1.0,1.0))
		self.assertEqual(rate,1.0)

	def run_experiment2(self):
		e = experiments.Experiment2().setup()
		Px,Py = mathlib.run_PCA(e.X,e.Y)
		return e.match_images("att",e.ni-len(e.tl),Px,Py)


class TestImages(unittest.TestCase):

	def test_rename_does_not_lose_files(self):
		with tempfile.TemporaryDirectory() as folder:
			for name in ("1.txt","0.txt","a.txt"):
				with open(os.path.join(folder,name),"w") as f:
					f.write(name)
			imglib.normalize_scene_images(folder)
			contents = []
			for name in ("0.txt","1.txt","2.txt"):
				with open(os.path.join(folder,name)) as f:
					contents.append(f.read())
			self.assertEqual(contents,["0.txt","1.txt","a.txt"])


if __name__=="__main__":
	unittest.main()
