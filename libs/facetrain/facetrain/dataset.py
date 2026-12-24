#coding:utf-8
'''The images of a training: where they are, and how to make them from photos'''
import os
import random
import shutil

from PIL import Image,ImageOps

GROUPS = ("training_faces","validation_faces","training_scenes","validation_scenes")
FOLDERS = ("training_images/faces","validation_images/faces","training_images/non_faces","validation_images/non_faces")

IMAGES = (".pgm",".png",".jpg",".jpeg",".bmp",".tif",".tiff",".webp",".ppm",".gif")

#Scenes are made smaller than this. The training takes crops of them at every scale anyway
SCENE_SIDE = 500

#A larger image is more likely a mistake, or made to use up the memory
MAX_PIXELS = 50*1000*1000

class DatasetError(Exception):
	pass


def list_images(folder):
	'''Every image inside of the folder and its subfolders, always in the same order'''
	found = []
	for path,folders,names in os.walk(folder):
		folders.sort()
		found += [os.path.join(path,n) for n in sorted(names) if n.lower().endswith(IMAGES)]
	return found


class Dataset():
	'''
		Faces already cropped, all of the same size and square, and photos of any size without any face. Each kind has
		images to train with and other ones to validate with:

			training_images/faces		training_images/non_faces
			validation_images/faces		validation_images/non_faces
	'''
	def __init__(self,folder):
		self._fill([list_images(os.path.join(folder,f)) for f in FOLDERS],["in %s" % (os.path.join(folder,f),) for f in FOLDERS])

	@classmethod
	def from_files(cls,training_faces,validation_faces,training_scenes,validation_scenes):
		'''The same, from four lists of files'''
		self = cls.__new__(cls)
		self._fill([list(training_faces),list(validation_faces),list(training_scenes),list(validation_scenes)],["in "+g for g in GROUPS])
		return self

	def _fill(self,lists,where):
		for files,w in zip(lists,where):
			if not files:
				raise DatasetError("There are no images "+w)
		self.training_faces,self.validation_faces,self.training_scenes,self.validation_scenes = lists

		width,height = image_size(self.training_faces[0])
		if width!=height:
			raise DatasetError("The faces have to be square, and %s has %dx%d pixels" % (self.training_faces[0],width,height))
		self.face_size = width

	def counts(self):
		return {g:len(getattr(self,g)) for g in GROUPS}


def image_size(path):
	try:
		with Image.open(path) as img:
			return img.size
	except (OSError,ValueError,SyntaxError,Image.DecompressionBombError) as e:
		raise DatasetError("%s could not be read as an image" % (path,)) from e

def read_grey(source):
	'''The photo in grey, turned as the camera says. source: path or file'''
	try:
		with Image.open(source) as img:
			if img.width*img.height>MAX_PIXELS:
				raise DatasetError("it is too large")
			return ImageOps.exif_transpose(img).convert("L")
	except (OSError,ValueError,SyntaxError,Image.DecompressionBombError) as e:
		raise DatasetError("it could not be read as an image") from e


def _split(names,validation,rnd):
	'''Which names are for validation: at least one, and never all'''
	names = sorted(names)
	rnd.shuffle(names)
	n = min(len(names)-1,max(1,round(len(names)*validation)))
	return set(names[:n])

def _person(name):
	'''The photos of a person are in a folder with their name. A photo out of any folder is of somebody else'''
	return name.split("/")[0] if "/" in name else name

def _face(img,size):
	side = min(img.size)
	if side<size:
		raise DatasetError("it is smaller than %dx%d" % (size,size))
	x,y = (img.width-side)//2,(img.height-side)//2
	return img.resize((size,size),Image.Resampling.BOX,box=(x,y,x+side,y+side))

def _scene(img,size):
	img.thumbnail((SCENE_SIDE,SCENE_SIDE),Image.Resampling.BOX)
	if min(img.size)<2*size:
		raise DatasetError("it is smaller than %dx%d" % (2*size,2*size))
	return img

def write_dataset(faces,scenes,folder,size=24,validation=0.2,mirror=True,seed=0):
	'''
		faces, scenes: dictionaries, from a name with / between folders to a function that opens the image. See build_dataset
	'''
	if os.path.exists(folder):
		raise DatasetError("%s already exists" % (folder,))
	if not 6<=size<=1000:
		raise DatasetError("The faces have to be from 6 to 1000 pixels wide")
	if not 0<validation<1:
		raise DatasetError("The share for validation has to be between 0 and 1")

	rnd = random.Random(seed)
	people = set(_person(n) for n in faces)
	if len(people)<2:
		raise DatasetError("Photos of the faces of at least 2 people are needed, to have different ones to train and to validate with")
	if len(scenes)<2:
		raise DatasetError("At least 2 photos without faces are needed, to have different ones to train and to validate with")

	kinds = [("faces","faces",faces,_split(people,validation,rnd),_person,_face),
		("scenes","non_faces",scenes,_split(scenes,validation,rnd),lambda name: name,_scene)]

	counts = {g:0 for g in GROUPS}
	skipped = []
	partial = folder+".partial"
	os.makedirs(partial)
	try:
		for kind,sub,files,for_validation,owner,prepare in kinds:
			for name in sorted(files):
				group = "validation" if owner(name) in for_validation else "training"
				try:
					with files[name]() as f:
						img = prepare(read_grey(f),size)
				except DatasetError as e:
					skipped.append({"file":kind+"/"+name,"reason":str(e)})
					continue

				#The names that came with the images are not used, as they can be anything
				out = os.path.join(partial,group+"_images",sub)
				os.makedirs(out,exist_ok=True)
				key = group+"_"+kind
				img.save(os.path.join(out,"%06d.pgm" % (counts[key],)))
				counts[key]+=1
				if kind=="faces" and group=="training" and mirror:
					ImageOps.mirror(img).save(os.path.join(out,"%06d.pgm" % (counts[key],)))
					counts[key]+=1

		for g in GROUPS:
			if counts[g]==0:
				raise DatasetError("No image was left for the "+g.replace("_"," ")+(": %s, %s" % (skipped[0]["file"],skipped[0]["reason"]) if skipped else ""))
		os.rename(partial,folder)
	except BaseException:
		shutil.rmtree(partial,ignore_errors=True)
		raise
	return {"images":counts,"skipped":skipped}

def build_dataset(faces,scenes,folder,size=24,validation=0.2,mirror=True,seed=0):
	'''
		Makes the folders that Dataset reads.

		faces: folder with photos already framed on the face. When there are several of a person, put them in a subfolder:
			the photos of a person are never used both to train and to validate
		scenes: folder with photos WITHOUT ANY FACE. One with a face spoils the training
		folder: to be created
		size: side of the faces, in pixels
		validation: share of the people, and of the scenes, to validate with
		mirror: also train with the faces mirrored

		Returns how many images there are, and the files that were skipped, with the reason
	'''
	def files(root):
		return {os.path.relpath(p,root).replace(os.sep,"/"):(lambda p=p: open(p,"rb")) for p in list_images(root)}
	return write_dataset(files(faces),files(scenes),folder,size,validation,mirror,seed)
