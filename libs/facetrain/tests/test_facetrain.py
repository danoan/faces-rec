#coding:utf-8
import dataclasses
import os
import shutil
import sys
import tempfile
import threading
import unittest

import numpy as np
from PIL import Image

import facetrain

sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import drawn


class TestTrain(unittest.TestCase):

	@classmethod
	def setUpClass(cls):
		cls.folder = tempfile.mkdtemp()
		cls.data = facetrain.Dataset(drawn.dataset(cls.folder+"/data"))
		cls.model = facetrain.train(cls.data,**drawn.QUICK)

	@classmethod
	def tearDownClass(cls):
		shutil.rmtree(cls.folder)

	def test_finds_faces(self):
		rnd = np.random.default_rng(5)
		detector = self.model.detector()
		found = 0
		for i in range(10):
			img = drawn.scene(rnd,200,150)
			img[40:88,60:108] = drawn.face(rnd,48)
			found += any(abs(b.x-60)<=12 and abs(b.y-40)<=12 and 36<=b.w<=64 for b in detector.detect(img,40))
		self.assertGreaterEqual(found,8)

	def test_stages(self):
		stages = self.model.stages
		self.assertEqual([s.number for s in stages],list(range(len(stages))))
		self.assertEqual(stages[-1].total_features,sum(s.features for s in stages))
		self.assertLess(stages[-1].false_positives,0.01)
		self.assertGreaterEqual(stages[-1].detection,0.9)
		self.assertEqual(self.model.reason,"stages")

	def test_same_seed_same_detector(self):
		threads = facetrain.train(self.data,threads=3,**drawn.QUICK)
		one = facetrain.train(self.data,threads=1,**drawn.QUICK)
		other = facetrain.train(self.data,**dict(drawn.QUICK,seed=2))
		self.assertEqual(threads.cascade,self.model.cascade)
		self.assertEqual(one.cascade,self.model.cascade)
		self.assertNotEqual(other.cascade,self.model.cascade)

	def test_progress(self):
		stages,features,searches = [],[],[]
		def on_stage(model):
			stages.append(model)
			model.save(self.folder+"/progress/cascade")
			model.detector()
		facetrain.train(self.data,on_stage=on_stage,on_feature=lambda *a: features.append(a),on_search=lambda *a: searches.append(a),**drawn.QUICK)
		self.assertEqual([len(m.stages) for m in stages],list(range(1,len(self.model.stages)+1)))
		self.assertEqual(len(features),self.model.stages[-1].total_features)
		self.assertEqual(searches[0],("training",0,200))
		with open(self.folder+"/progress/cascade","rb") as f:
			self.assertEqual(f.read(),self.model.cascade)
		self.assertEqual(os.listdir(self.folder+"/progress"),["cascade"])

	def test_cancel(self):
		done = []
		model = facetrain.train(self.data,on_stage=done.append,cancelled=lambda: len(done)>=2,**drawn.QUICK)
		self.assertEqual(model.reason,"cancelled")
		self.assertEqual(len(model.stages),2)
		self.assertTrue(self.model.stages[1][:6]==model.stages[1][:6])
		model.detector()

		nothing = facetrain.train(self.data,cancelled=lambda: True,**drawn.QUICK)
		self.assertEqual((nothing.reason,nothing.stages),("cancelled",[]))
		self.assertRaises(facetrain.TrainingError,nothing.save,self.folder+"/nothing")
		self.assertRaises(facetrain.TrainingError,nothing.detector)

	def test_errors_of_the_caller(self):
		def fail(*args):
			raise KeyboardInterrupt()
		for name in ("on_stage","on_feature","on_search","cancelled"):
			self.assertRaises(KeyboardInterrupt,facetrain.train,self.data,**dict(drawn.QUICK,**{name:fail}))
		facetrain.train(self.data,**dict(drawn.QUICK,stages=1))		#It can train again

	def test_one_at_a_time(self):
		started,go_on = threading.Event(),threading.Event()
		def wait(*args):
			started.set()
			go_on.wait(20)
		t = threading.Thread(target=facetrain.train,args=(self.data,),kwargs=dict(drawn.QUICK,stages=1,on_search=wait))
		t.start()
		try:
			self.assertTrue(started.wait(20))
			self.assertRaises(facetrain.TrainingError,facetrain.train,self.data,**drawn.QUICK)
		finally:
			go_on.set()
			t.join()

	def test_bad_options(self):
		for bad in (dict(stages=0),dict(step=0),dict(detection=1.5),dict(smallest_feature=25),dict(stage_false_positives=0),dict(faces=0),dict(scenes=-1),dict(stage_detection=float("nan"))):
			with self.assertRaises((facetrain.TrainingError,ValueError),msg=str(bad)):
				facetrain.train(self.data,**dict(drawn.QUICK,**bad))
		with self.assertRaisesRegex(TypeError,"stage_max"):
			facetrain.train(self.data,stage_max=3)

	def test_bad_images(self):
		def broken(path):
			with open(path,"wb") as f:
				f.write(b"not an image")
		rnd = np.random.default_rng(0)
		for name,write,message in (
			("small",lambda p: Image.fromarray(drawn.face(rnd,20)).save(p),"20x20"),
			("broken",broken,"could not be read")):
			folder = drawn.dataset(self.folder+"/"+name,(20,10),(3,3))
			write(folder+"/training_images/faces/5.png")
			with self.assertRaisesRegex(facetrain.DatasetError,message):
				facetrain.train(folder,**drawn.QUICK)

	def test_scenes_run_out(self):
		folder = drawn.dataset(self.folder+"/few",(100,50),(1,1))
		model = facetrain.train(folder,**dict(drawn.QUICK,stages=25,scenes=2000,false_positives=0.0))
		self.assertIn(model.reason,("no_images","no_improvement"))
		self.assertTrue(model.stages)


class TestDataset(unittest.TestCase):

	def setUp(self):
		self.folder = tempfile.mkdtemp()
		self.rnd = np.random.default_rng(1)

	def tearDown(self):
		shutil.rmtree(self.folder)

	def test_missing(self):
		self.assertRaises(facetrain.DatasetError,facetrain.Dataset,self.folder+"/nothing")
		drawn.dataset(self.folder+"/d",(2,2),(2,0))
		self.assertRaisesRegex(facetrain.DatasetError,"validation_images/non_faces",facetrain.Dataset,self.folder+"/d")

	def test_build(self):
		#Each person has a grey level of their own, to know later where each one went
		for person in range(10):
			for i in range(3):
				drawn.save(np.full((60,40),20*person+10,np.uint8),"%s/faces/person %d/%d.png" % (self.folder,person,i))
		drawn.save(np.zeros((10,10),np.uint8),self.folder+"/faces/person 1/tiny.png")
		open(self.folder+"/faces/person 1/broken.jpg","w").close()
		open(self.folder+"/faces/notes.txt","w").close()
		for i in range(5):
			drawn.save(drawn.scene(self.rnd,900,600),"%s/scenes/%d.jpg" % (self.folder,i))

		report = facetrain.build_dataset(self.folder+"/faces",self.folder+"/scenes",self.folder+"/out")
		data = facetrain.Dataset(self.folder+"/out")
		self.assertEqual(report["images"],{"training_faces":8*3*2,"validation_faces":2*3,"training_scenes":4,"validation_scenes":1})
		self.assertEqual(report["images"],data.counts())
		self.assertEqual(data.face_size,24)
		self.assertEqual(sorted(s["file"] for s in report["skipped"]),["faces/person 1/broken.jpg","faces/person 1/tiny.png"])

		def level(path):
			with Image.open(path) as img:
				return img.getpixel((0,0))
		people = [set(level(p) for p in files) for files in (data.training_faces,data.validation_faces)]
		self.assertFalse(people[0]&people[1])
		with Image.open(data.training_scenes[0]) as img:
			self.assertEqual(img.size,(500,333))
		self.assertRaises(facetrain.DatasetError,facetrain.build_dataset,self.folder+"/faces",self.folder+"/scenes",self.folder+"/out")

	def test_build_too_little(self):
		drawn.save(drawn.face(self.rnd),self.folder+"/faces/a/1.png")
		drawn.save(drawn.face(self.rnd),self.folder+"/faces/a/2.png")
		for i in range(2):
			drawn.save(drawn.scene(self.rnd),"%s/scenes/%d.png" % (self.folder,i))
		self.assertRaisesRegex(facetrain.DatasetError,"2 people",facetrain.build_dataset,self.folder+"/faces",self.folder+"/scenes",self.folder+"/out")
		drawn.save(np.zeros((10,10),np.uint8),self.folder+"/faces/b/1.png")
		self.assertRaisesRegex(facetrain.DatasetError,"smaller",facetrain.build_dataset,self.folder+"/faces",self.folder+"/scenes",self.folder+"/out")
		self.assertEqual(sorted(os.listdir(self.folder)),["faces","scenes"])


if __name__=="__main__":
	unittest.main()
