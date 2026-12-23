#The rest is in pyproject.toml. This compiles the C++ library, that facedetect opens with ctypes
from glob import glob

from setuptools import Extension,setup

CPP = "libs/facedetect/cpp"

setup(ext_modules=[Extension("facedetect._native",
	sources=[CPP+"/facedetect.cpp"]+sorted(glob(CPP+"/*/source/*.cpp")),
	depends=glob(CPP+"/*.h")+glob(CPP+"/*/headers/*.h"),
	include_dirs=[CPP],
	language="c++",
	extra_compile_args=["-std=gnu++14","-O3","-fvisibility=hidden","-w"])])
