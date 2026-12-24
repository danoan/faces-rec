#The rest is in pyproject.toml. This compiles the C++ libraries, that facedetect and facetrain open with ctypes
from glob import glob

from setuptools import Extension,setup

DETECT = "libs/facedetect/cpp"
TRAIN = "libs/facetrain/cpp"

def sources(cpp):
	return sorted(glob(cpp+"/*.cpp"))+sorted(glob(cpp+"/*/source/*.cpp"))

def headers(cpp):
	return glob(cpp+"/*.h")+glob(cpp+"/*/headers/*.h")

FLAGS = ["-std=gnu++14","-O3","-fvisibility=hidden","-w"]

setup(ext_modules=[
	Extension("facedetect._native",sources=sources(DETECT),depends=headers(DETECT),include_dirs=[DETECT],language="c++",extra_compile_args=FLAGS),
	Extension("facetrain._native",sources=sources(TRAIN)+sources(DETECT),depends=headers(TRAIN)+headers(DETECT),include_dirs=[TRAIN,DETECT],
		language="c++",extra_compile_args=FLAGS+["-pthread"],extra_link_args=["-pthread"])])
