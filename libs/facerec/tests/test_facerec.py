#coding:utf-8
import os
import tempfile
import unittest

import numpy as np

import facerec


def drawn_people(n_people,n_photos,noise=12,seed=0):
	'''Each person is a random pattern, and each photo has other lighting and noise'''
	rnd = np.random.RandomState(seed)
	faces,names = [],[]
	for p in range(n_people):
		person = np.kron(rnd.randint(60,196,(8,8)),np.ones((4,4)))
		for _ in range(n_photos):
			photo = person*rnd.uniform(0.7,1.2)+rnd.uniform(-20,20)+rnd.normal(0,noise,person.shape)
			faces.append(facerec.prepare_face(np.clip(photo,0,255).astype(np.uint8),(0,0,32,32)))
			names.append("person %d" % (p,))
	return faces,names


class TestRecognizer(unittest.TestCase):

	def setUp(self):
		#The last 5 people and the last photo of each one are not in the database
		faces,names = drawn_people(15,5)
		self.db = [i for i in range(50) if i%5!=4]
		self.faces,self.names = faces,names
		self.recognizer = facerec.FaceRecognizer().fit([faces[i] for i in self.db],[names[i] for i in self.db])

	def test_known_and_unknown_people(self):
		#The threshold is chosen to refuse strangers and accept known people equally well, so it makes mistakes on both sides
		matches = [(self.recognizer.identify(self.faces[i]),self.names[i]) for i in range(4,50,5)]
		self.assertTrue(all(m.closest==name for m,name in matches))
		self.assertGreaterEqual(sum(m.name==name for m,name in matches),8)

		strangers = [self.recognizer.identify(f) for f in self.faces[50:]]
		self.assertGreaterEqual(sum(m.name is None for m in strangers),18)
		for m in strangers+[m for m,_ in matches]:
			self.assertEqual(m.name is None,m.distance>self.recognizer.threshold)
			self.assertIn(m.closest,self.names[:50])

		self.assertGreater(self.recognizer.expected_known,0.8)
		self.assertGreater(self.recognizer.expected_unknown,0.8)

	def test_a_photo_of_the_database_is_itself(self):
		self.assertAlmostEqual(self.recognizer.identify(self.faces[0]).distance,0,places=5)

	def test_says_when_the_photos_are_not_good_enough(self):
		faces,names = drawn_people(10,4)
		rnd = np.random.RandomState(3)
		noise = [rnd.randint(0,256,(32,32)).astype(np.uint8) for _ in faces]
		r = facerec.FaceRecognizer().fit(noise,names)
		self.assertLess(r.expected_known+r.expected_unknown,1.3)

	def test_save_and_load(self):
		with tempfile.TemporaryDirectory() as folder:
			path = os.path.join(folder,"model")		#The name is kept as it is
			self.recognizer.save(path)
			self.assertEqual(os.listdir(folder),["model"])
			loaded = facerec.FaceRecognizer.load(path)
			self.assertEqual((loaded.threshold,loaded.expected_known),(self.recognizer.threshold,self.recognizer.expected_known))
			np.testing.assert_array_equal(loaded.eigenfaces,self.recognizer.eigenfaces)
			for i in (4,9,60):
				self.assertEqual(loaded.identify(self.faces[i]),self.recognizer.identify(self.faces[i]))

			with open(path,"rb") as f:
				whole = f.read()
			for content in (b"",b"text",whole[:2000]):
				with open(path,"wb") as f:
					f.write(content)
				self.assertRaises(facerec.ModelError,facerec.FaceRecognizer.load,path)
			with open(path,"wb") as f:
				np.savez(f,version="faces-rec-model-1",names=np.array([{"a":1}],dtype=object))
			self.assertRaises(facerec.ModelError,facerec.FaceRecognizer.load,path)
			self.assertRaises(FileNotFoundError,facerec.FaceRecognizer.load,path+"x")

	def test_look_inside(self):
		r = self.recognizer
		E = r.eigenfaces.reshape(len(r.eigenvalues),-1)
		self.assertEqual(r.eigenfaces.shape[1:],(32,32))
		np.testing.assert_allclose(E.dot(E.T),np.eye(len(E)),atol=1e-9)
		self.assertTrue( (np.diff(r.eigenvalues)<=0).all() )
		self.assertTrue( (E.max(axis=1)>=-E.min(axis=1)).all() )		#Not their negatives
		np.testing.assert_allclose(r.average_face,np.mean([self.faces[i] for i in self.db],axis=0),atol=1e-9)

		#What is compared are the descriptions
		a,b = r.describe(self.faces[4]),r.describe(self.faces[0])
		self.assertAlmostEqual(np.linalg.norm(a),1)
		self.assertLessEqual(r.identify(self.faces[4]).distance,np.linalg.norm(a-b)+1e-9)

		#With more eigenfaces, it is more like the face
		face = self.faces[0].astype(float)
		errors = [np.linalg.norm(r.rebuild(self.faces[0],n)-face) for n in range(len(E)+1)]
		self.assertTrue( (np.diff(errors)<=1e-6).all() )
		self.assertLess(errors[-1],errors[0]/2)
		np.testing.assert_allclose(r.rebuild(self.faces[0],0),r.average_face)
		np.testing.assert_allclose(r.rebuild(self.faces[0]),r.rebuild(self.faces[0],len(E)))

		for i in (4,60):
			ranking,match = r.ranking(self.faces[i]),r.identify(self.faces[i])
			self.assertEqual(ranking[0],(match.closest,match.distance))
			self.assertEqual(sorted(n for n,_ in ranking),sorted(set(self.names[:50])))
			self.assertEqual([d for _,d in ranking],sorted(d for _,d in ranking))

		empty = facerec.FaceRecognizer()
		for look in (lambda: empty.average_face,lambda: empty.eigenfaces,lambda: empty.describe(face),lambda: empty.rebuild(face),lambda: empty.ranking(face)):
			self.assertRaises(ValueError,look)
		self.assertRaises(ValueError,r.rebuild,face[:20])

	def test_one_photo_of_each_person(self):
		faces,names = drawn_people(8,2,noise=5)
		r = facerec.FaceRecognizer().fit(faces[::2],names[::2])
		self.assertIsNone(r.expected_known)
		right = sum(r.identify(f).closest==n for f,n in zip(faces[1::2],names[1::2]))
		self.assertGreaterEqual(right,7)

	def test_small_databases(self):
		faces,names = drawn_people(2,2)
		facerec.FaceRecognizer().fit(faces,names)
		facerec.FaceRecognizer().fit(faces[:3],names[:3])
		self.assertRaises(ValueError,facerec.FaceRecognizer().fit,faces[:2],names[:2])		#One person
		self.assertRaises(ValueError,facerec.FaceRecognizer().fit,faces[1:3],names[1:3])	#Two photos
		self.assertRaises(ValueError,facerec.FaceRecognizer().fit,[],[])
		self.assertRaises(ValueError,facerec.FaceRecognizer().fit,faces,names[:3])
		self.assertRaises(ValueError,facerec.FaceRecognizer().fit,[faces[0]]*4,names)		#The same image
		self.assertRaises(ValueError,facerec.FaceRecognizer().identify,faces[0])
		self.assertRaises(ValueError,self.recognizer.identify,faces[0][:20])


class TestPrepare(unittest.TestCase):

	def test_lighting_is_evened_out(self):
		photo = np.random.RandomState(0).randint(0,100,(60,80)).astype(np.uint8)
		a = facerec.prepare_face(photo,(10,5,40,40)).astype(int)
		b = facerec.prepare_face((photo*2+40).astype(np.uint8),(10,5,40,40)).astype(int)
		self.assertEqual(a.shape,(32,32))
		self.assertLess(np.abs(a-b).mean(),4)

	def test_only_the_box_matters(self):
		photo = np.random.RandomState(0).randint(0,256,(60,80)).astype(np.uint8)
		np.testing.assert_array_equal(facerec.prepare_face(photo,(10,5,40,40)),facerec.prepare_face(photo[5:45,10:50],(0,0,40,40)))
		facerec.prepare_face(photo,(60,40,40,40))		#Partly outside
		self.assertRaises(ValueError,facerec.prepare_face,photo,(100,0,10,10))


if __name__=="__main__":
	unittest.main()
