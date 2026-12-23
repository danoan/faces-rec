#coding:utf-8
import numpy as np
from PIL import Image,ImageOps

FACE_SIZE = 32

def prepare_face(grey,box,size=FACE_SIZE):
	'''
		Cuts a face from a photo, always with the same size and with the lighting evened out. The faces of the
		database and the ones to identify have to be prepared in the same way: with this function.

		grey: 2-D array of uint8. box: x, y, w and h of the face
		Returns a size x size array of uint8
	'''
	x,y,w,h = box[:4]
	img = Image.fromarray(np.ascontiguousarray(grey))
	left,top = max(0,x),max(0,y)
	right,bottom = min(img.width,x+w),min(img.height,y+h)
	if right<=left or bottom<=top:
		raise ValueError("The face is outside of the photo")

	#Cut before resizing, or the pixels around the box would count too. When it gets smaller, Pillow averages the pixels
	face = img.crop((left,top,right,bottom)).resize((size,size),Image.Resampling.BILINEAR)
	return np.array(ImageOps.equalize(face))
