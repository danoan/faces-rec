#coding:utf-8
'''
Finds faces in a grey image (Viola-Jones).

	import facedetect
	detector = facedetect.Detector()
	for box in detector.detect(grey,min_face=40):		#grey: 2-D numpy array, 0 to 255
		print(box.x,box.y,box.w,box.h,box.score)

The work is done by the C++ library, see cpp/facedetect.h.
'''
import collections
import ctypes
import glob
import os

import numpy as np

__all__ = ["Box","Detector","DetectionError","DEFAULT_CASCADE"]

_HERE = os.path.dirname(os.path.abspath(__file__))

#Trained with LFW and SUN2012, see the README
DEFAULT_CASCADE = os.path.join(_HERE,"data","cascade_lfw_sun_24x24")

#score: by how much the votes exceeded what was needed. windows: how many windows around this one were also accepted
Box = collections.namedtuple("Box","x y w h score windows")

class DetectionError(Exception):
	pass


class _Box(ctypes.Structure):
	_fields_ = [("x",ctypes.c_int),("y",ctypes.c_int),("w",ctypes.c_int),("h",ctypes.c_int),
		("score",ctypes.c_double),("windows",ctypes.c_int)]

def _load_library():
	#Compiled by pip, or by the makefile when the package is used from the repository
	built = sorted(glob.glob(os.path.join(_HERE,"_native*.so"))) + [os.path.join(_HERE,"..","build","libfacedetect.so")]
	path = next( (p for p in built if os.path.exists(p)),None )
	if path is None:
		raise ImportError("The C++ library is not compiled. Run: pip install . (or make, in libs/facedetect)")

	lib = ctypes.CDLL(path)
	lib.fd_load.restype = ctypes.c_void_p
	lib.fd_load.argtypes = [ctypes.c_char_p,ctypes.c_char_p,ctypes.c_int]
	lib.fd_free.restype = None
	lib.fd_free.argtypes = [ctypes.c_void_p]
	lib.fd_smallest_face.restype = ctypes.c_int
	lib.fd_smallest_face.argtypes = [ctypes.c_void_p]
	lib.fd_detect.restype = ctypes.c_int
	lib.fd_detect.argtypes = [ctypes.c_void_p,ctypes.c_void_p,ctypes.c_int,ctypes.c_int,ctypes.c_int,
		ctypes.POINTER(ctypes.POINTER(_Box)),ctypes.c_char_p,ctypes.c_int]
	lib.fd_free_boxes.restype = None
	lib.fd_free_boxes.argtypes = [ctypes.POINTER(_Box)]
	return lib

_lib = _load_library()


class Detector():
	def __init__(self,cascade=DEFAULT_CASCADE):
		self._handle = None
		error = ctypes.create_string_buffer(1024)
		self._handle = _lib.fd_load(os.fsencode(cascade),error,len(error))
		if not self._handle:
			raise DetectionError(error.value.decode("utf-8","replace"))

	def __del__(self):
		if getattr(self,"_handle",None):
			_lib.fd_free(self._handle)
			self._handle = None

	@property
	def smallest_face(self):
		'''Side, in pixels, of the smallest face it can find'''
		return _lib.fd_smallest_face(self._handle)

	def detect(self,grey,min_face=0):
		'''
			grey: 2-D array of grey levels from 0 to 255
			min_face: side, in pixels, of the smallest face to look for. The larger it is, the faster

			Returns a list of Box, the best score first
		'''
		grey = np.asarray(grey)
		if grey.ndim!=2 or grey.dtype!=np.uint8:
			raise ValueError("A 2-D array of uint8 is needed, not %s of %d dimensions" % (grey.dtype,grey.ndim))
		grey = np.ascontiguousarray(grey)

		error = ctypes.create_string_buffer(1024)
		boxes = ctypes.POINTER(_Box)()
		n = _lib.fd_detect(self._handle,grey.ctypes.data,grey.shape[1],grey.shape[0],int(min_face),ctypes.byref(boxes),error,len(error))
		if n<0:
			raise DetectionError(error.value.decode("utf-8","replace"))
		try:
			return [Box(b.x,b.y,b.w,b.h,b.score,b.windows) for b in boxes[:n]] if n else []
		finally:
			_lib.fd_free_boxes(boxes)
