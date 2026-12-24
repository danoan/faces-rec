#coding:utf-8
'''What the program does with photos, on top of the two libraries'''
import os

import facedetect
import facerec
import numpy as np
from PIL import Image,ImageDraw,ImageFont,ImageOps

#A face that really is there is accepted in many neighbour windows. Chosen on the validation photos of LFW and SUN2012:
#three windows lose 1% of the faces, and leave less than half of the boxes that are not faces
MIN_WINDOWS = 3

#Of the shorter side of the photo
SMALLEST_FACE = 0.05

#A photo to enroll must have one main face. Another one is ignored if it has at most this share of its support
MAX_SECOND_FACE = 0.25

class PhotoError(Exception):
	pass


def read_photo(path,name=None):
	'''The photo in colour, turned as the camera says. path can also be an open file, and then name is how the errors call it'''
	path,file = name or path,path
	try:
		with Image.open(file) as img:
			return ImageOps.exif_transpose(img).convert("RGB")
	except FileNotFoundError:
		raise PhotoError("%s does not exist" % (path,)) from None
	except (OSError,ValueError,SyntaxError,Image.DecompressionBombError) as e:
		raise PhotoError("%s could not be read as a photo" % (path,)) from e

def to_grey(photo):
	return np.array(photo.convert("L"))

def find_faces(detector,grey,min_face=None,min_windows=MIN_WINDOWS):
	if min_face is None:
		min_face = int(min(grey.shape)*SMALLEST_FACE)
	return [b for b in detector.detect(grey,min_face) if b.windows>=min_windows]

def main_face(boxes):
	'''The only important face of the photo. Raises PhotoError if there is none, or more than one'''
	support = lambda b: b.windows*b.w
	boxes = sorted(boxes,key=support,reverse=True)
	if not boxes:
		raise PhotoError("no face was found")
	if len(boxes)>1 and support(boxes[1])>MAX_SECOND_FACE*support(boxes[0]):
		raise PhotoError("there is more than one face")
	return boxes[0]

def read_people(folder):
	'''Lists (person, path of a photo) from a folder that has one folder for each person'''
	if not os.path.isdir(folder):
		raise PhotoError("%s is not a folder" % (folder,))
	photos = []
	for person in sorted(os.listdir(folder)):
		path = os.path.join(folder,person)
		if person.startswith(".") or not os.path.isdir(path):
			continue
		for name in sorted(os.listdir(path)):
			if not name.startswith(".") and os.path.isfile(os.path.join(path,name)):
				photos.append( (person,os.path.join(path,name)) )
	if not photos:
		raise PhotoError("%s has no photos. It needs one folder for each person, with their photos inside" % (folder,))
	return photos

def enroll(people,min_face=None,min_windows=MIN_WINDOWS):
	'''
		people: a folder that has one folder for each person, or a dict with the photos of each person: {"Ana":["1.jpg",...]}
		Returns the recognizer, how many photos of each person it has, and the list of (path, why it was skipped)
	'''
	if isinstance(people,dict):
		photos = [(person,path) for person in sorted(people) for path in people[person]]
	else:
		photos = read_people(people)
	return enroll_files([(person,path,path) for person,path in photos],min_face,min_windows)

def enroll_files(photos,min_face=None,min_windows=MIN_WINDOWS):
	'''Like enroll. photos: (person, name of the photo, its path or open file) of each one. If the third is a function, it is called to open it'''
	detector = facedetect.Detector()
	faces,names,skipped = [],[],[]
	for person,path,file in photos:
		try:
			grey = to_grey(read_photo(file() if callable(file) else file,path))
			box = main_face(find_faces(detector,grey,min_face,min_windows))
		except PhotoError as e:
			skipped.append( (path,str(e)) )
			continue
		faces.append(facerec.prepare_face(grey,box))
		names.append(person)

	counts = {n:names.count(n) for n in sorted(set(names))}
	try:
		return facerec.FaceRecognizer().fit(faces,names),counts,skipped
	except ValueError as e:
		reasons = "".join("\n  %s: %s" % s for s in skipped)
		raise PhotoError("The %d photos that could be used are not enough: %s%s" % (len(faces),e,reasons)) from e

def identify(recognizer,photo,min_face=None,min_windows=MIN_WINDOWS):
	'''photo: its path, or a 2-D array of grey levels. Lists (box, match) of each face'''
	grey = photo if isinstance(photo,np.ndarray) else to_grey(read_photo(photo))
	return [(box,recognizer.identify(facerec.prepare_face(grey,box))) for box in find_faces(facedetect.Detector(),grey,min_face,min_windows)]

def draw(photo,boxes,labels,path):
	photo = photo.copy()
	pen = ImageDraw.Draw(photo)
	line = max(1,min(photo.size)//250)
	font = ImageFont.load_default(size=max(10,min(photo.size)//30))
	for box,label in zip(boxes,labels):
		pen.rectangle((box.x,box.y,box.x+box.w-1,box.y+box.h-1),outline=(0,255,0),width=line)
		if label:
			place = pen.textbbox((box.x,box.y+box.h+line),label,font=font)
			pen.rectangle(place,fill=(0,0,0))
			pen.text((box.x,box.y+box.h+line),label,font=font,fill=(0,255,0))
	try:
		photo.save(path)
	except (OSError,ValueError) as e:
		raise PhotoError("%s could not be written: %s" % (path,e)) from e
