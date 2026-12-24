#coding:utf-8
'''What the service keeps, in plain files:

	models/ID/training.json		what was asked, and how it is going
	models/ID/cascade			the detector, up to the last stage that was done
	dataset/uploads/NAME		the datasets that were sent

The recognizers are in recognizers.py
'''
import datetime
import glob
import io
import json
import os
import re
import secrets
import shutil
import zipfile
import zlib

import facedetect
import facetrain
from facetrain.dataset import IMAGES,write_dataset

NAME = re.compile(r"^[A-Za-z0-9][A-Za-z0-9_-]{0,63}\Z")

#The one that comes with the facedetect library
DEFAULT_MODEL = "default"

ENDED = ("done","cancelled","failed","interrupted")

#Of a zip, once it is open
MAX_FILES = 100*1000
MAX_FILE_BYTES = 50*1000*1000
MAX_TOTAL_BYTES = 5*1000*1000*1000

class NotFound(Exception):
	pass

class Conflict(Exception):
	pass


def now():
	return datetime.datetime.now(datetime.timezone.utc).isoformat(timespec="seconds")

def write_json(path,content):
	#Whoever reads it at the same time finds the old one or the new one, and never half of it
	partial = "%s.%d.partial" % (path,os.getpid())
	with open(partial,"w",encoding="utf-8") as f:
		json.dump(content,f,indent=1)
	os.replace(partial,path)

def read_json(path):
	with open(path,encoding="utf-8") as f:
		return json.load(f)


class Store():
	def __init__(self,folder,datasets=None):
		self.folder = os.path.abspath(folder)
		self._models = os.path.join(self.folder,"models")
		self._uploads = os.path.join(self.folder,"dataset","uploads")
		self._registered = dict(datasets or {})

		for partial in glob.glob(os.path.join(glob.escape(self._uploads),"*.partial")):
			shutil.rmtree(partial,ignore_errors=True)		#Left by a service that was killed

	#Datasets

	def dataset_folder(self,name):
		if name in self._registered:
			return self._registered[name]
		folder = os.path.join(self._uploads,name)
		if not NAME.match(name) or not os.path.isdir(folder):
			raise NotFound("There is no dataset called "+name)
		return folder

	def dataset(self,name):
		folder = self.dataset_folder(name)
		try:
			data = facetrain.Dataset(folder)
		except facetrain.DatasetError as e:
			raise Conflict("The dataset cannot be used: %s" % (e,)) from e
		return {"name":name,"face_size":data.face_size,"images":data.counts()}

	def datasets(self):
		names = set(self._registered)
		if os.path.isdir(self._uploads):
			names |= set(n for n in os.listdir(self._uploads) if NAME.match(n))
		found = []
		for n in sorted(names):
			try:
				found.append(self.dataset(n))
			except (NotFound,Conflict):
				pass
		return found

	def add_dataset(self,name,file,validation,mirror):
		'''file: a zip with a folder called faces and another one called scenes'''
		if name in self._registered or os.path.exists(os.path.join(self._uploads,name)):
			raise Conflict("There is already a dataset called "+name)
		try:
			with zipfile.ZipFile(file) as z:
				faces,scenes = _zip_groups(z)
				os.makedirs(self._uploads,exist_ok=True)
				report = write_dataset(faces,scenes,os.path.join(self._uploads,name),validation=validation,mirror=mirror)
		except zipfile.BadZipFile as e:
			raise facetrain.DatasetError("The file is not a zip, or it is damaged") from e
		except FileExistsError as e:
			raise Conflict("There is already a dataset called "+name) from e
		return dict(self.dataset(name),skipped=report["skipped"])

	#Trainings and models

	def model_folder(self,id):
		folder = os.path.join(self._models,id)
		if not NAME.match(id) or not os.path.isfile(os.path.join(folder,"training.json")):
			raise NotFound("There is no training called "+id)
		return folder

	def training(self,id):
		return read_json(os.path.join(self.model_folder(id),"training.json"))

	def trainings(self):
		'''The newest first'''
		found = [read_json(p) for p in glob.glob(os.path.join(glob.escape(self._models),"*","training.json"))]
		return sorted(found,key=lambda t: (t["created"],t["id"]),reverse=True)

	def new_training(self,dataset,options):
		folder = self.dataset_folder(dataset)
		self.dataset(dataset)
		id = datetime.datetime.now().strftime("%Y%m%d-%H%M%S-")+secrets.token_hex(3)
		os.makedirs(os.path.join(self._models,id))
		training = {"id":id,"state":"queued","dataset":dataset,"dataset_folder":folder,"options":options,"created":now(),"started":None,"ended":None,
			"reason":None,"error":None,"stages":[],"progress":None}
		write_json(os.path.join(self._models,id,"training.json"),training)
		return training

	def update(self,id,**changes):
		training = dict(self.training(id),**changes)
		write_json(os.path.join(self.model_folder(id),"training.json"),training)
		return training

	def cascade(self,id):
		'''Path of the cascade'''
		if id==DEFAULT_MODEL:
			return facedetect.DEFAULT_CASCADE
		path = os.path.join(self.model_folder(id),"cascade")
		if not os.path.isfile(path):
			raise Conflict("The training %s has not finished its first stage, so it has no detector" % (id,))
		return path


def zip_images(z,error):
	'''For each image of the zip, the parts of its path and a function that opens it. error: the exception to raise'''
	total = 0
	files = z.infolist()
	if len(files)>MAX_FILES:
		raise error("The zip has more than %d files" % (MAX_FILES,))

	for info in files:
		parts = _zip_name(info).replace("\\","/").split("/")
		if info.is_dir() or "__MACOSX" in parts or parts[-1].startswith(".") or not parts[-1].lower().endswith(IMAGES):
			continue

		def read(info=info):
			try:
				return io.BytesIO(z.read(info))
			except (zipfile.BadZipFile,zlib.error,EOFError,RuntimeError,NotImplementedError) as e:
				raise error("it could not be taken out of the zip") from e
		total += info.file_size
		if info.file_size>MAX_FILE_BYTES or total>MAX_TOTAL_BYTES:
			raise error("The images of the zip are too large")
		yield parts,read

def _zip_name(info):
	#Some programs write the names in UTF-8 without saying so, and then the accents come out wrong
	if not info.flag_bits & 0x800:
		try:
			return info.filename.encode("cp437").decode("utf-8")
		except UnicodeError:
			pass
	return info.filename

def _zip_groups(z):
	groups = {"faces":{},"scenes":{}}
	for parts,read in zip_images(z,facetrain.DatasetError):
		where = next( (i for i,p in enumerate(parts[:-1]) if p.lower() in groups),None )
		if where is None:
			continue
		group = groups[parts[where].lower()]
		name = "/".join(parts[where+1:])
		if name in group:
			raise facetrain.DatasetError("The zip has two images called "+"/".join(parts))
		group[name] = read

	for g in groups:
		if not groups[g]:
			raise facetrain.DatasetError("The zip has no images inside of a folder called "+g)
	return groups["faces"],groups["scenes"]
