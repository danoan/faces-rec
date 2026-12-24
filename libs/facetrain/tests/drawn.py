#coding:utf-8
'''Drawn faces and scenes, to train small detectors quickly without photos of anybody'''
import os

import numpy as np
from PIL import Image

def face(rnd,size=24):
	'''Two dark eyes and a dark mouth on a lighter face, with random contrast, brightness, position and noise'''
	light,contrast = rnd.uniform(70,150),rnd.uniform(0.4,1.2)
	zoom,dx,dy = rnd.uniform(0.88,1.12),rnd.uniform(-1,1),rnd.uniform(-1,1)
	y,x = np.mgrid[0:size,0:size]*24.0/size
	x,y = (x-12)/zoom+12-dx,(y-12)/zoom+12-dy
	v = np.full((size,size),40.0)
	v[(y>=6)&(y<10)&(((x>=4)&(x<9))|((x>=15)&(x<20)))] = -60
	v[(y>=16)&(y<19)&(x>=7)&(x<17)] = -40
	return np.clip(light+contrast*v+rnd.uniform(-6,6,v.shape),0,255).astype(np.uint8)

def scene(rnd,width=160,height=120):
	'''Rectangles of random greys over a gradient'''
	y,x = np.mgrid[0:height,0:width]
	v = rnd.uniform(80,170)+rnd.uniform(-50,50)*x/width+rnd.uniform(-50,50)*y/height
	for i in range(width*height//250):
		w,h = rnd.integers(2,30,2)
		x0,y0 = rnd.integers(0,width-3),rnd.integers(0,height-3)
		v[y0:y0+h,x0:x0+w] = rnd.uniform(10,245)
	return np.clip(v+rnd.uniform(-6,6,v.shape),0,255).astype(np.uint8)

def save(pixels,path):
	os.makedirs(os.path.dirname(path),exist_ok=True)
	Image.fromarray(pixels).save(path)

def dataset(folder,faces=(150,80),scenes=(12,8),seed=0):
	rnd = np.random.default_rng(seed)
	for i,group in enumerate(("training","validation")):
		for n in range(faces[i]):
			save(face(rnd),"%s/%s_images/faces/%d.png" % (folder,group,n))
		for n in range(scenes[i]):
			save(scene(rnd),"%s/%s_images/non_faces/%d.png" % (folder,group,n))
	return folder

#Enough to find drawn faces, in about a second
QUICK = dict(stages=3,stage_features=10,step=4,smallest_feature=8,faces=150,validation_faces=80,scenes=200,validation_scenes=200,seed=1)
