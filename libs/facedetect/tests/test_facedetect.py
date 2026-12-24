#coding:utf-8
import os
import random
import tempfile
import unittest
from concurrent.futures import ThreadPoolExecutor

import numpy as np
from PIL import Image

import facedetect

SEINFELD = os.path.join(os.path.dirname(os.path.abspath(__file__)),"..","..","..","dataset","samples","raw_validacao_analise","seinfeld.pgm")


class TestDetector(unittest.TestCase):

	@classmethod
	def setUpClass(cls):
		cls.detector = facedetect.Detector()
		with Image.open(SEINFELD) as img:
			cls.grey = np.array(img.convert("L"))

	def test_finds_the_four_faces(self):
		boxes = self.detector.detect(self.grey,min_face=24)
		self.assertEqual([b.score for b in boxes],sorted((b.score for b in boxes),reverse=True))
		for cx,cy in ((105,130),(227,170),(324,217),(410,172)):		#Centres of the labelled faces
			self.assertTrue(any(b.x<cx<b.x+b.w and b.y<cy<b.y+b.h and b.w>40 for b in boxes),(cx,cy))

	def test_min_face(self):
		self.assertEqual(self.detector.smallest_face,24)
		self.assertTrue(all(b.w>=60 for b in self.detector.detect(self.grey,min_face=60)))
		self.assertEqual(self.detector.detect(self.grey,min_face=5000),[])

	def test_brightness_and_contrast_do_not_matter(self):
		darker = (self.grey//2+20).astype(np.uint8)
		before = self.detector.detect(self.grey,40)
		after = self.detector.detect(darker,40)
		self.assertEqual([b[:4] for b in before[:4]],[b[:4] for b in after[:4]])

	def test_views_of_arrays(self):
		#The rows of a cut are not next to each other in memory
		cut = self.grey[10:,20:]
		self.assertEqual(self.detector.detect(cut,40),self.detector.detect(cut.copy(),40))

	def test_nothing_to_find(self):
		self.assertEqual(self.detector.detect(np.zeros((10,10),np.uint8)),[])
		self.assertEqual(self.detector.detect(np.full((60,80),128,np.uint8)),[])

	def test_wrong_images(self):
		for wrong in (np.zeros((9,9,3),np.uint8),np.zeros((9,9)),np.zeros(9,np.uint8)):
			self.assertRaises(ValueError,self.detector.detect,wrong)
		self.assertRaises(facedetect.DetectionError,self.detector.detect,np.zeros((0,5),np.uint8))

	def test_many_threads(self):
		expected = self.detector.detect(self.grey,40)
		with ThreadPoolExecutor(4) as pool:
			for boxes in pool.map(lambda _: self.detector.detect(self.grey,40),range(8)):
				self.assertEqual(boxes,expected)


class TestCascadeFiles(unittest.TestCase):

	def refused(self,content):
		with tempfile.TemporaryDirectory() as folder:
			path = os.path.join(folder,"cascade")
			with open(path,"w") as f:
				f.write(content)
			try:
				detector = facedetect.Detector(path)
			except facedetect.DetectionError:
				return True
			#If it is still a valid cascade, using it has to be harmless
			detector.detect(np.random.RandomState(0).randint(0,256,(40,50)).astype(np.uint8))
			return False

	def test_missing_or_old(self):
		self.assertRaises(facedetect.DetectionError,facedetect.Detector,"/there/is/no/cascade")
		self.assertTrue(self.refused(""))
		self.assertTrue(self.refused("3\n0.5\n24\n24\n"))

	def test_damaged(self):
		with open(facedetect.DEFAULT_CASCADE) as f:
			lines = f.read().split("\n")[:1500]
		start = ["faces-rec-cascade-2","1"]
		stage = lines[2:]
		n = 3
		one_stage = start+stage[:3]+[str(n)]+stage[4:]		#The first stage, with only its first features
		self.assertFalse(self.refused("\n".join(one_stage)))
		self.assertTrue(self.refused("\n".join(one_stage[:100])))

		rnd = random.Random(0)
		refused = 0
		for _ in range(300):
			damaged = list(one_stage)
			damaged[rnd.randrange(1,300)] = rnd.choice(["-1","0","1","7","23","25","1000000","99999999999999999999","x",""])
			refused += self.refused("\n".join(damaged))
		self.assertGreater(refused,50)


if __name__=="__main__":
	unittest.main()
