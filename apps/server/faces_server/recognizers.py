#coding:utf-8
'''The recognizers that the service keeps. The photos are not kept:

	models/recognizers/NAME/recognizer.json		who it knows, and how well it should work
	models/recognizers/NAME/model.npz			what was learnt, as saved by facerec
'''
import io
import os
import shutil
import tempfile
import threading
import zipfile

import facerec
import numpy as np
from facetrain.dataset import MAX_PIXELS
from faces import photos
from PIL import Image

from .store import NAME,Conflict,NotFound,now,read_json,write_json,zip_images

#Each photo takes about a tenth of a second, and the answer only comes in the end
MAX_PHOTOS = 2000

#Of the side of the pictures of the eigenfaces: each pixel becomes a square of this size
ENLARGE = 8


class Recognizers():
	def __init__(self,folder):
		self._folder = os.path.join(os.path.abspath(folder),"models","recognizers")
		self._one_at_a_time = threading.Lock()
		if os.path.isdir(self._folder):
			for n in os.listdir(self._folder):
				if n.startswith(".new-"):
					shutil.rmtree(os.path.join(self._folder,n),ignore_errors=True)		#Left by a service that was killed

	def _path(self,name):
		folder = os.path.join(self._folder,name)
		if not NAME.match(name) or not os.path.isfile(os.path.join(folder,"recognizer.json")):
			raise NotFound("There is no recognizer called "+name)
		return folder

	def get(self,name):
		return read_json(os.path.join(self._path(name),"recognizer.json"))

	def list(self):
		names = sorted(n for n in os.listdir(self._folder) if NAME.match(n)) if os.path.isdir(self._folder) else []
		found = []
		for n in names:
			try:
				found.append(self.get(n))
			except (NotFound,OSError):
				pass		#It was deleted meanwhile
		return found

	def file(self,name):
		return os.path.join(self._path(name),"model.npz")

	def load(self,name):
		try:
			return facerec.FaceRecognizer.load(self.file(name))
		except FileNotFoundError as e:
			raise NotFound("There is no recognizer called "+name) from e
		except facerec.ModelError as e:
			raise Conflict("The recognizer %s cannot be used: its file is damaged, or of another version" % (name,)) from e

	def add(self,name,file,min_face=None,min_windows=photos.MIN_WINDOWS):
		'''file: a zip with one folder for each person'''
		taken = Conflict("There is already a recognizer called %s. Delete it first" % (name,))
		if os.path.exists(os.path.join(self._folder,name)):
			raise taken
		try:
			with zipfile.ZipFile(file) as z:
				people = _zip_people(z)
				with self._one_at_a_time:
					recognizer,counts,skipped = photos.enroll_files(people,min_face,min_windows)
		except zipfile.BadZipFile as e:
			raise photos.PhotoError("The file is not a zip, or it is damaged") from e

		content = {"name":name,"created":now(),"people":counts,"eigenfaces":len(recognizer.eigenvalues),"threshold":recognizer.threshold,
			"expected_known":recognizer.expected_known,"expected_unknown":recognizer.expected_unknown}
		os.makedirs(self._folder,exist_ok=True)
		#Made aside, so that it is never seen incomplete
		partial = tempfile.mkdtemp(prefix=".new-",dir=self._folder)
		try:
			recognizer.save(os.path.join(partial,"model.npz"))
			write_json(os.path.join(partial,"recognizer.json"),content)
			try:
				os.rename(partial,os.path.join(self._folder,name))
			except OSError as e:
				raise (taken if os.path.exists(os.path.join(self._folder,name)) else e) from e
		finally:
			shutil.rmtree(partial,ignore_errors=True)
		return dict(content,skipped=[{"file":path,"reason":reason} for path,reason in skipped])

	def delete(self,name):
		shutil.rmtree(self._path(name))

	def average(self,name):
		return _picture(self.load(name).average_face)

	def eigenface(self,name,number):
		'''number: from 1. The middle grey is zero'''
		faces = self.load(name).eigenfaces
		if number>len(faces):
			raise NotFound("The recognizer %s only has %d eigenfaces" % (name,len(faces)))
		face = faces[number-1]
		return _picture(127.5+127.5*face/np.abs(face).max())


def not_too_large(file):
	'''The same file, if it is not an image that would use up the memory once it is open'''
	try:
		with Image.open(file) as img:
			pixels = img.width*img.height
	except Exception:
		pixels = 0		#It is not a photo, and who reads it will say so
	if pixels>MAX_PIXELS:
		raise photos.PhotoError("it is too large")
	file.seek(0)
	return file

def _picture(face):
	img = Image.fromarray(np.clip(np.rint(face),0,255).astype(np.uint8))
	out = io.BytesIO()
	img.resize((img.width*ENLARGE,img.height*ENLARGE),Image.Resampling.NEAREST).save(out,"PNG")
	return out.getvalue()

def _zip_people(z):
	'''Lists (person, name of the photo, function that opens it). The person is the folder where the photo is'''
	found = []
	for path,read in zip_images(z,photos.PhotoError):
		if len(path)>1 and path[-2].strip(" ."):
			found.append( (path[-2],"/".join(path),lambda read=read: not_too_large(read())) )
	if not found:
		raise photos.PhotoError("The zip has no photos. It needs one folder for each person, with their photos inside")
	if len(found)>MAX_PHOTOS:
		raise photos.PhotoError("The zip has %d photos, and the limit is %d" % (len(found),MAX_PHOTOS))
	return sorted(found,key=lambda f: f[:2])
