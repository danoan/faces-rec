#coding:utf-8
import collections
import ctypes
import dataclasses
import glob
import os
import random
import tempfile
import threading
import time

import numpy as np
from PIL import Image

from .dataset import GROUPS,Dataset,DatasetError,image_size

class TrainingError(Exception):
	pass

#Of the cascade up to this stage, on the validation images: false_positives is the share of the scenes taken for faces, and
#detection the share of the faces recognised. images: how many the stage was trained with
Stage = collections.namedtuple("Stage","number features total_features images false_positives detection seconds")

REASONS = {
	0: "reached",			#The false positive rate that was asked for
	1: "stages",			#The maximum number of stages
	2: "no_improvement",	#The features cannot tell the images that are left apart
	3: "no_images",			#Too few images are left that fool the detector. More photos without faces are needed
	4: "cancelled"
}

@dataclasses.dataclass(frozen=True)
class Options():
	stages: int = 25					#At most
	stage_features: int = 200			#At most, in each stage
	false_positives: float = 1e-6		#It ends when at most this share of the scenes passes the whole cascade
	detection: float = 0.9				#Share of the faces that the whole cascade has to keep
	stage_false_positives: float = 0.5	#A stage is done when at most this share of the scenes passes it
	stage_detection: float = 0.995		#Share of the faces that each stage has to keep
	step: int = 2						#Pixels between a feature and the next. Smaller is slower and better
	smallest_feature: int = 4			#Pixels
	faces: int = 5000					#At most
	validation_faces: int = 1300		#At most
	scenes: int = 5000					#Crops of the scenes that each stage is trained with
	validation_scenes: int = 5000
	seed: int = 0						#The same seed, images and options give the same detector
	threads: int = 0					#0: one for each processor. They do not change the result


class _Options(ctypes.Structure):
	_fields_ = [("window",ctypes.c_int),("step",ctypes.c_int),("smallest_feature",ctypes.c_int),
		("false_positives",ctypes.c_double),("detection",ctypes.c_double),("stage_false_positives",ctypes.c_double),("stage_detection",ctypes.c_double),
		("stages",ctypes.c_int),("stage_features",ctypes.c_int),("faces",ctypes.c_int),("validation_faces",ctypes.c_int),
		("scenes",ctypes.c_int),("validation_scenes",ctypes.c_int),("first_scenes",ctypes.c_int),("seed",ctypes.c_int),("threads",ctypes.c_int)]

class _Stage(ctypes.Structure):
	_fields_ = [("number",ctypes.c_int),("features",ctypes.c_int),("total_features",ctypes.c_int),("images",ctypes.c_int),
		("false_positives",ctypes.c_double),("detection",ctypes.c_double)]

_Load = ctypes.CFUNCTYPE(ctypes.c_int,ctypes.c_void_p,ctypes.c_int,ctypes.c_int,ctypes.POINTER(ctypes.c_ubyte),ctypes.c_int,ctypes.c_int)
_Cancelled = ctypes.CFUNCTYPE(ctypes.c_int,ctypes.c_void_p)
_Started = ctypes.CFUNCTYPE(None,ctypes.c_void_p,ctypes.c_int)
_Feature = ctypes.CFUNCTYPE(None,ctypes.c_void_p,ctypes.c_int,ctypes.c_int,ctypes.c_double,ctypes.c_double)
_StageDone = ctypes.CFUNCTYPE(None,ctypes.c_void_p,ctypes.POINTER(_Stage),ctypes.c_char_p)
_Searching = ctypes.CFUNCTYPE(None,ctypes.c_void_p,ctypes.c_int,ctypes.c_int,ctypes.c_int)
_Message = ctypes.CFUNCTYPE(None,ctypes.c_void_p,ctypes.c_char_p)

class _Callbacks(ctypes.Structure):
	_fields_ = [("user",ctypes.c_void_p),("load",_Load),("cancelled",_Cancelled),("started",_Started),("feature",_Feature),
		("stage",_StageDone),("searching",_Searching),("message",_Message)]

def _load_library():
	#Compiled by pip, or by the makefile when the package is used from the repository
	here = os.path.dirname(os.path.abspath(__file__))
	built = sorted(glob.glob(os.path.join(here,"_native*.so"))) + [os.path.join(here,"..","build","libfacetrain.so")]
	path = next( (p for p in built if os.path.exists(p)),None )
	if path is None:
		raise ImportError("The C++ library is not compiled. Run: pip install . (or make, in libs/facetrain)")

	lib = ctypes.CDLL(path)
	lib.ft_train.restype = ctypes.c_int
	lib.ft_train.argtypes = [ctypes.POINTER(_Options),ctypes.c_int*4,ctypes.POINTER(ctypes.c_int)*4,ctypes.POINTER(_Callbacks),ctypes.c_char_p,ctypes.c_int]
	return lib

_lib = _load_library()

#The random choices of the C++ library are shared by the whole process
_training = threading.Lock()


class Model():
	'''
		What a training made.

		cascade: the content of the file that facedetect.Detector reads
		stages: list of Stage
		reason: why the training ended. One of reached, stages, no_improvement, no_images and cancelled
		options: the Options that were used
	'''
	def __init__(self,cascade,stages,reason,options):
		self.cascade,self.stages,self.reason,self.options = cascade,stages,reason,options

	def _need_stage(self):
		if self.cascade is None:
			raise TrainingError("The training ended (%s) before its first stage was done, so there is no detector" % (self.reason,))

	def save(self,path):
		self._need_stage()
		folder = os.path.dirname(os.path.abspath(path))
		os.makedirs(folder,exist_ok=True)
		#Whoever opens it while it is written finds the old one, and never half of a file
		partial = "%s.%d.partial" % (path,os.getpid())
		with open(partial,"wb") as f:
			f.write(self.cascade)
		os.replace(partial,path)

	def detector(self):
		'''A facedetect.Detector with this cascade'''
		import facedetect
		self._need_stage()
		with tempfile.TemporaryDirectory() as folder:
			path = os.path.join(folder,"cascade")
			self.save(path)
			return facedetect.Detector(path)


def _choose(files,n,seed):
	'''At most n of the files, always the same ones for a seed'''
	return list(files) if len(files)<=n else random.Random(seed).sample(files,n)

def train(data,on_stage=None,on_feature=None,on_search=None,cancelled=None,**options):
	'''
		Trains a detector. It can take from seconds to hours, depending on the options.

		data: Dataset, or the folder of one
		options: see Options. For example stages=10, seed=1
		on_stage(model): called after each stage, with the Model so far. model.stages[-1] is the stage that was just done
		on_feature(stage,features,false_positives,detection): called after each feature. The rates are those of the stage alone
		on_search(kind,have,wanted): called when it starts to look for scenes that fool the detector. kind: training or validation
		cancelled(): called often. When it returns True, the training ends with the stages that were already done

		Returns a Model. Only one training can run at a time in a process.
	'''
	if not isinstance(data,Dataset):
		data = Dataset(data)
	try:
		options = Options(**options)
	except TypeError:
		unknown = sorted(set(options)-set(f.name for f in dataclasses.fields(Options)))
		raise TypeError("Unknown options: "+", ".join(unknown)) from None

	groups = [_choose(data.training_faces,options.faces,options.seed),_choose(data.validation_faces,options.validation_faces,options.seed),
		data.training_scenes,data.validation_scenes]
	if not _training.acquire(blocking=False):
		raise TrainingError("Another training is running in this process")
	try:
		return _train(groups,data.face_size,options,on_stage,on_feature,on_search,cancelled)
	finally:
		_training.release()

def _train(groups,face_size,options,on_stage,on_feature,on_search,cancelled):
	stages = []
	model = Model(None,stages,None,options)
	errors = []			#An exception cannot go through the C++ code: it is kept, and raised at the end
	clock = [time.monotonic()]

	def guarded(f,when_it_fails=None):
		def call(user,*args):
			if errors:
				return when_it_fails
			try:
				return f(*args)
			except BaseException as e:
				errors.append(e)
				return when_it_fails
		return call

	def load(group,index,pixels,width,height):
		path = groups[group][index]
		try:
			with Image.open(path) as img:
				grey = np.asarray(img.convert("L"))
		except (OSError,ValueError,SyntaxError) as e:
			raise DatasetError("%s could not be read as an image" % (path,)) from e
		if grey.shape!=(height,width):
			raise DatasetError("%s has %dx%d pixels, and %dx%d were expected" % (path,grey.shape[1],grey.shape[0],width,height))
		ctypes.memmove(pixels,np.ascontiguousarray(grey).ctypes.data,width*height)
		return 1

	def is_cancelled():
		return 1 if cancelled is not None and cancelled() else 0

	def stage(s,cascade):
		now = time.monotonic()
		s = s.contents
		stages.append( Stage(s.number,s.features,s.total_features,s.images,s.false_positives,s.detection,now-clock[0]) )
		clock[0] = now
		model.cascade = cascade
		if on_stage is not None:
			on_stage(Model(cascade,list(stages),None,options))

	def feature(number,features,false_positives,detection):
		if on_feature is not None:
			on_feature(number,features,false_positives,detection)

	def searching(training,have,wanted):
		if on_search is not None:
			on_search("training" if training else "validation",have,have+wanted)

	callbacks = _Callbacks(None,_Load(guarded(load,0)),_Cancelled(guarded(is_cancelled,1)),_Started(),_Feature(guarded(feature)),
		_StageDone(guarded(stage)),_Searching(guarded(searching)),_Message())

	#The size of every face is the same, but it is only known for sure when each one is loaded
	sizes = [ [(face_size,face_size)]*len(g) for g in groups[:2] ] + [ [image_size(p) for p in g] for g in groups[2:] ]
	sizes = [np.array(s,dtype=np.intc).reshape(-1) for s in sizes]
	pointers = (ctypes.POINTER(ctypes.c_int)*4)(*[s.ctypes.data_as(ctypes.POINTER(ctypes.c_int)) for s in sizes])
	counts = (ctypes.c_int*4)(*[len(g) for g in groups])

	o = options
	native = _Options(face_size,o.step,o.smallest_feature,o.false_positives,o.detection,o.stage_false_positives,o.stage_detection,
		o.stages,o.stage_features,o.faces,o.validation_faces,o.scenes,o.validation_scenes,o.scenes,o.seed,o.threads or os.cpu_count() or 1)

	error = ctypes.create_string_buffer(1024)
	reason = _lib.ft_train(ctypes.byref(native),counts,pointers,ctypes.byref(callbacks),error,len(error))
	if errors:
		raise errors[0]
	if reason<0:
		raise TrainingError(error.value.decode("utf-8","replace"))
	model.reason = REASONS[reason]
	return model
