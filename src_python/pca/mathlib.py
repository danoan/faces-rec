# coding:utf-8
import numpy as np

from facerec.eigenfaces import Eigenfaces,average_image,build_transpose_covariance_matrix,choose_threshold,find_all_heigen

'''
	General Comments

		-Images are the columns of the matrices

'''

#Find the Highest Eigenpair of Matrix A by the power method
def find_heigen(A):
	if A.shape[0]!=A.shape[1]:
		raise ValueError("A should be square")

	MIN_DIFF = 1e-12
	MAX_IT = 500

	yk = np.ones((A.shape[1],1))
	mk = 0
	for it in range(MAX_IT):
		xk = A.dot(yk)
		mk = xk[np.argmax(np.abs(xk)),0]
		if mk==0:
			break

		yk_1 = xk/mk
		diff = np.linalg.norm(yk-yk_1)
		yk = yk_1
		if diff<=MIN_DIFF:
			break

	return (yk,mk)


def get_distance(v1,v2):
	return np.linalg.norm(v1-v2)


def run_PCA(X,Y,n=0):
	"""
		X: Trainning DB
		Y: Test DB
		n: Number of eigenvector to use
	"""
	space = Eigenfaces(X,n)
	return (space.project(X),space.project(Y))
