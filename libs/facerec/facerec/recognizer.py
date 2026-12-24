#coding:utf-8
import collections
import os
import zipfile

import numpy as np

from .eigenfaces import Eigenfaces,choose_threshold

#name: None if the face is of somebody that is not in the database. closest: the most similar person, even so
Match = collections.namedtuple("Match","name distance closest")

_VERSION = "faces-rec-model-1"
_FOLDS = 5

#Eigenfaces used, as a share of the photos. The last ones are only noise. Chosen with LFW
_SHARE = 0.75

class ModelError(Exception):
	pass


class _Space():
	'''
		Where faces are compared. Each eigenface counts the same, and only the direction matters: with the plain
		eigenfaces, the first ones, that are mostly the lighting, decide everything. Distances go from 0 to 2.
	'''
	def __init__(self,X,n):
		eigenfaces = Eigenfaces(X,n)
		self.mean = eigenfaces.mean
		self.axes = eigenfaces.faces/np.sqrt(eigenfaces.eigenvalues)

	def project(self,Y):
		P = self.axes.T.dot(Y-self.mean)
		return P/np.maximum(np.linalg.norm(P,axis=0),1e-12)


def _distances(A,B):
	'''Between each column of A and each one of B, all of length 1'''
	return np.sqrt(np.maximum(0,2-2*A.T.dot(B)))


class FaceRecognizer():
	'''
		n_eigenfaces: how many eigenfaces are used, at most
		After fit, threshold is the distance above which a face is of somebody unknown. expected_known and
		expected_unknown are the shares of faces of known people that are recognized, and of unknown ones that are
		refused, estimated with the database itself. None if there were not enough photos to know.
	'''
	def __init__(self,n_eigenfaces=80):
		self.n_eigenfaces = n_eigenfaces
		self.names = None

	def fit(self,faces,names):
		'''faces: images of the same size, see prepare_face. names: whose each one is'''
		names = np.array([str(n) for n in names])
		faces = [np.asarray(f) for f in faces]
		if len(faces)!=len(names):
			raise ValueError("%d faces, but %d names" % (len(faces),len(names)))
		if len(set(names))<2:
			raise ValueError("At least two people are needed")
		if len(set(f.shape for f in faces))!=1:
			raise ValueError("The faces do not have the same size")

		X = self._columns(faces)
		if np.ptp(X,axis=1).max()==0:
			raise ValueError("All the faces are the same image")

		n = self._calibrate(X,names)
		self.face_shape = faces[0].shape
		self.names = names
		self._space = _Space(X,n)
		self._vectors = self._space.project(X)
		return self

	def identify(self,face):
		'''face: an image like the ones given to fit. Returns a Match'''
		d = self._distances_to(face)
		i = int(np.argmin(d))
		closest = str(self.names[i])
		return Match(closest if d[i]<=self.threshold else None,float(d[i]),closest)

	#To look inside

	@property
	def average_face(self):
		'''The average of the faces of the database, as an image of numbers from 0 to 255'''
		self._needs_faces()
		return self._space.mean.reshape(self.face_shape)*255

	@property
	def eigenvalues(self):
		'''How much the faces of the database differ along each eigenface, the most important first'''
		self._needs_faces()
		return 1/np.sum(self._space.axes**2,axis=0)

	@property
	def eigenfaces(self):
		'''
			The eigenfaces that are used, the most important first: an array of n images. Each one has length 1, and positive
			and negative numbers. An eigenface and its negative are the same direction.
		'''
		lengths = np.sqrt(self.eigenvalues)
		return (self._space.axes*lengths).T.reshape((-1,)+self.face_shape)

	def describe(self,face):
		'''The numbers that are compared: how much the face has of each eigenface. Two faces are as different as the distance between them'''
		x = self._column(face)
		return self._space.project(x)[:,0]

	def rebuild(self,face,n=None):
		'''
			The face, made again with the average and the n first eigenfaces only (default: all that are used). It shows what
			the recognizer keeps of a face. Numbers from about 0 to 255
		'''
		x = self._column(face)
		E = self.eigenfaces.reshape(-1,x.shape[0])[:n]
		return (self._space.mean+E.T.dot(E.dot(x-self._space.mean))).reshape(self.face_shape)*255

	def ranking(self,face):
		'''Lists (name, distance) of everybody in the database, the most similar first. The distance is to their closest photo'''
		d = self._distances_to(face)
		closest = {}
		for name,distance in zip(self.names,d):
			closest[str(name)] = min(float(distance),closest.get(str(name),np.inf))
		return sorted(closest.items(),key=lambda c: c[1])

	def _needs_faces(self):
		if self.names is None:
			raise ValueError("The recognizer has no faces yet: call fit or load")

	def _column(self,face):
		self._needs_faces()
		face = np.asarray(face)
		if face.shape!=self.face_shape:
			raise ValueError("The face is %s, and the ones of the database are %s" % (face.shape,self.face_shape))
		return self._columns([face])

	def _distances_to(self,face):
		x = self._column(face)
		return _distances(self._vectors,self._space.project(x))[:,0]

	def _columns(self,faces):
		return np.array([f.ravel() for f in faces],dtype=np.float64).T/255

	def _calibrate(self,X,names):
		'''
			Some people are taken out, to be the unknown ones, and one photo of each of the others, to be recognized
			with the photos that are left. It is repeated until everybody was unknown once.
			Returns how many eigenfaces to use.
		'''
		people = sorted(set(names))
		photos = {p:np.flatnonzero(names==p) for p in people}
		folds = min(_FOLDS,len(people))
		known,unknown = [],[]
		parts = []

		for f in range(folds):
			out = set(people[f::folds])
			strangers = [i for p in people if p in out for i in photos[p]]
			test = [photos[p][f%len(photos[p])] for p in people if p not in out and len(photos[p])>1]
			left = np.array([i for p in people if p not in out for i in photos[p] if i not in test])
			if len(left)<2:
				#Too few to spare: only the strangers can be tested
				left,test = np.array([i for p in people if p not in out for i in photos[p]]),[]
			if len(left)<2 or np.ptp(X[:,left],axis=1).max()==0:
				continue
			parts.append( (left,strangers,test) )

		if not parts:
			raise ValueError("There are too few photos: give at least two of each person, or three people")

		#Distances grow with the number of eigenfaces, so it has to be the same here and with all the photos
		n = max(1,min(self.n_eigenfaces,int(_SHARE*min(len(left) for left,_,_ in parts))))
		for left,strangers,test in parts:
			space = _Space(X[:,left],n)
			vectors = space.project(X[:,left])
			d = _distances(vectors,space.project(X[:,strangers]))
			unknown += [float(v) for v in d.min(axis=0)]
			if test:
				d = _distances(vectors,space.project(X[:,test]))
				known += [(float(d[:,k].min()),names[left[d[:,k].argmin()]]==names[t]) for k,t in enumerate(test)]

		self.expected_known = self.expected_unknown = None
		if known:
			self.threshold = choose_threshold(known,unknown)
			self.expected_known = float(np.mean([right and d<=self.threshold for d,right in known]))
			self.expected_unknown = float(np.mean([d>self.threshold for d in unknown]))
		else:
			#One photo of each person: it is only known how close strangers get
			self.threshold = float(np.quantile(unknown,0.05))
		return n

	def save(self,path):
		if self.names is None:
			raise ValueError("The recognizer has no faces yet: call fit")
		#Written aside first, so that a failure does not destroy a model that already exists
		temporary = "%s.part" % (path,)
		try:
			with open(temporary,"wb") as f:
				np.savez_compressed(f,version=_VERSION,n_eigenfaces=self.n_eigenfaces,names=self.names,face_shape=self.face_shape,
					threshold=self.threshold,mean=self._space.mean,axes=self._space.axes,vectors=self._vectors,
					expected=[np.nan if e is None else e for e in (self.expected_known,self.expected_unknown)])
			os.replace(temporary,path)
		finally:
			if os.path.exists(temporary):
				os.remove(temporary)

	@classmethod
	def load(cls,path):
		try:
			with np.load(path,allow_pickle=False) as f:		#A model with pickles could run any code
				if str(f["version"])!=_VERSION:
					raise ModelError("%s is of another version" % (path,))
				r = cls(int(f["n_eigenfaces"]))
				r.names = f["names"]
				r.face_shape = tuple(int(v) for v in f["face_shape"])
				r.threshold = float(f["threshold"])
				r.expected_known,r.expected_unknown = [None if np.isnan(e) else float(e) for e in f["expected"]]
				r._space = _Space.__new__(_Space)
				r._space.mean,r._space.axes,r._vectors = f["mean"],f["axes"],f["vectors"]
		except (ValueError,KeyError,TypeError,AttributeError,EOFError,zipfile.BadZipFile) as e:
			raise ModelError("%s is not a model made by this program" % (path,)) from e

		pixels = int(np.prod(r.face_shape))
		n = r._space.axes.shape[1] if r._space.axes.ndim==2 else -1
		if r._space.mean.shape!=(pixels,1) or r._space.axes.shape!=(pixels,n) or r._vectors.shape!=(n,len(r.names)):
			raise ModelError("%s is damaged" % (path,))
		return r
