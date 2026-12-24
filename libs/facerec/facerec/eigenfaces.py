#coding:utf-8
'''
	Images are the columns of the matrices
'''
import numpy as np

#Find all the eigenpairs of the symmetric matrix A ordered from the highest to the lowest
def find_all_heigen(A):
	S,W = np.linalg.eigh(A)
	order = np.argsort(S)[::-1]
	return S[order],W[:,order]

def average_image(X):
	return np.mean(X,axis=1,dtype=np.float64).reshape(-1,1)

def build_transpose_covariance_matrix(X):
	'''
		X has one row per pixel and one column per image. The covariance matrix is pixels x pixels, too big.
		If w is an eigenvector of this one (images x images), X.dot(w) is an eigenvector of the covariance matrix.
	'''
	return X.T.dot(X)/X.shape[1]


class Eigenfaces():
	"""
		The space spanned by the n main eigenfaces of the images (columns) of X. If n is 0, by all of them.
	"""
	def __init__(self,X,n=0):
		self.mean = average_image(X)
		A = X - self.mean

		S,W = find_all_heigen(build_transpose_covariance_matrix(A))

		#Subtracting the mean leaves at most (images-1) directions. The others are only rounding errors
		useful = int(np.sum(S > S[0]*1e-10)) if S[0]>0 else 0
		if n>0:
			useful = min(n,useful)

		self.eigenvalues = S[:useful]
		self.faces = A.dot(W[:,:useful])
		self.faces = self.faces/np.linalg.norm(self.faces,axis=0)

		#An eigenface and its negative are the same direction, and which one comes out depends on the computer.
		#It is always the one whose largest number is positive
		largest = np.abs(self.faces).argmax(axis=0)
		self.faces = self.faces*np.sign(self.faces[largest,np.arange(useful)])

	def project(self,Y):
		#The images are compared with the ones of X, so it is the average of X that has to be subtracted
		return self.faces.T.dot(Y - self.mean)


def choose_threshold(known,unknown):
	"""
		Distance above which a face is said to be of an unknown person.

		known: list of (distance to the closest image, True if that image is of the right person)
		unknown: list of distances to the closest image, for people that are not in the database

		Maximizes the average of the share of known faces that are recognized and the share of unknown ones
		that are refused. It should not be computed with the images used to test.
	"""
	distances = sorted([d for d,_ in known] + list(unknown))
	cuts = [distances[0]/2.0] + [(a+b)/2.0 for a,b in zip(distances,distances[1:])] + [distances[-1]*1.01]

	def score(t):
		recognized = sum(1 for d,right in known if right and d<=t)/float(len(known))
		refused = sum(1 for d in unknown if d>t)/float(len(unknown))
		return recognized+refused

	return max(cuts,key=score)
