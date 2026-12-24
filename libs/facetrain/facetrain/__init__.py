#coding:utf-8
'''
Trains a face detector (Viola-Jones).

	import facetrain
	data = facetrain.Dataset("dataset/24x24/lfw_sun")
	model = facetrain.train(data,stages=5,faces=1000,scenes=1000,seed=1,on_stage=print)
	model.save("my_cascade")
	boxes = model.detector().detect(grey)		#grey: 2-D numpy array, 0 to 255

build_dataset makes the folders that Dataset reads, from your own photos. The work is done by the C++ library, see
cpp/facetrain.h.
'''
from .dataset import Dataset,DatasetError,build_dataset
from .training import Model,Options,Stage,TrainingError,train

__all__ = ["Dataset","DatasetError","Model","Options","Stage","TrainingError","build_dataset","train"]
