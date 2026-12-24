#coding:utf-8
import unittest

import numpy as np

from facerec.eigenfaces import Eigenfaces,choose_threshold,find_all_heigen


class TestEigenpairs(unittest.TestCase):

	def test_all_pairs_are_ordered(self):
		B = np.random.RandomState(0).rand(6,6)
		A = B+B.T
		S,W = find_all_heigen(A)
		self.assertTrue( (np.diff(S)<=0).all() )
		np.testing.assert_allclose(A.dot(W),W*S,atol=1e-9)


class TestEigenfaces(unittest.TestCase):

	def setUp(self):
		self.X = np.random.RandomState(1).rand(200,12)*255

	def test_same_result_as_the_full_covariance(self):
		space = Eigenfaces(self.X)
		A = self.X-self.X.mean(axis=1).reshape(-1,1)
		S,W = np.linalg.eigh(A.dot(A.T)/12)
		self.assertEqual(space.faces.shape,(200,11))
		np.testing.assert_allclose(space.eigenvalues,S[::-1][:11],rtol=1e-9)
		np.testing.assert_allclose(np.abs(np.sum(space.faces*W[:,::-1][:,:11],axis=0)),1,atol=1e-7)

	def test_faces_are_orthonormal(self):
		faces = Eigenfaces(self.X,5).faces
		np.testing.assert_allclose(faces.T.dot(faces),np.eye(5),atol=1e-9)

	def test_first_faces_keep_the_most_variance(self):
		full = Eigenfaces(self.X).project(self.X)
		np.testing.assert_allclose(Eigenfaces(self.X,3).project(self.X),full[:3],atol=1e-8)
		self.assertTrue( (np.diff((full**2).sum(axis=1))<=1e-6).all() )

	def test_projection_does_not_depend_on_the_other_test_images(self):
		space = Eigenfaces(self.X)
		alone,together,Px = space.project(self.X[:,:1]),space.project(self.X[:,:4]),space.project(self.X)
		np.testing.assert_allclose(alone[:,0],together[:,0],atol=1e-8)
		np.testing.assert_allclose(alone[:,0],Px[:,0],atol=1e-8)


class TestThreshold(unittest.TestCase):

	def test_separable(self):
		t = choose_threshold([(1,True),(2,True),(3,True)],[5,6])
		self.assertTrue(3<t<5)

	def test_wrong_matches_do_not_count_as_recognized(self):
		t = choose_threshold([(1,True),(2,True),(9,False)],[5,6])
		self.assertTrue(2<t<5)


if __name__=="__main__":
	unittest.main()
