#coding:utf-8
'''
Builds the folders used to train and to test the face detector:

	python3 apps/training/prepare_dataset.py faces  dataset/lfw dataset/24x24/lfw_sun
	python3 apps/training/prepare_dataset.py scenes dataset/downloads/SUN2012pascalformat.tar.gz dataset/24x24/lfw_sun

	training_images/faces, validation_images/faces          24x24 crops of LFW
	training_images/non_faces, validation_images/non_faces  SUN2012 photos where nobody was annotated
	test_images/labels_faces.txt, labels_non_faces.txt      whole LFW and SUN2012 photos, for evaluate.out

Each person and each photo is in only one of training, validation and test.
Needs pillow.
'''
import io
import os
import random
import re
import sys
import tarfile
import zlib

from PIL import Image,ImageOps

SIZE = 24
PHOTO_SIDE = 500

#Where the face is in the 250x250 photos of LFW: x, y and side. The same as in LFWcrop
LFW_FACE = (83,92,83)

#At most this number of photos of each person, because some have hundreds
MAX_PER_PERSON = 8

TEST_FACES = 400
TEST_SCENES = 400

#Names of the annotated objects that have, or may have, a face
PEOPLE = re.compile(r"\b(person|people|man|men|woman|women|child|children|boy|girl|baby|face|head|crowd|audience|human|player|pedestrian|worker|"
	r"statue|sculpture|bust|mannequin|doll|poster|painting|picture|photo|photograph|portrait|mask|figure|figurine|billboard|television|tv|screen)s?\b",re.I)
NAME = re.compile(r"<name>([^<]*)</name>")


def group(name):
	'''training, validation or test. Always the same for the same name'''
	r = zlib.crc32(name.encode("utf-8"))%100
	return "training" if r<70 else ("validation" if r<85 else "test")

def folder(path):
	os.makedirs(path,exist_ok=True)
	return path

def crop_face(img,rnd):
	'''The detector does not look at every position and size, so the crops are not perfectly centred either'''
	x,y,side = LFW_FACE
	s = side*rnd.uniform(0.92,1.10)
	cx = x+side/2.0+side*rnd.uniform(-0.04,0.04)
	cy = y+side/2.0+side*rnd.uniform(-0.04,0.04)
	return img.resize((SIZE,SIZE),Image.Resampling.BOX,box=(cx-s/2,cy-s/2,cx+s/2,cy+s/2))

def faces(lfw,out):
	rnd = random.Random(0)
	counts = {"training":0,"validation":0,"test":0}
	labels = []

	people = sorted(p for p in os.listdir(lfw) if os.path.isdir(os.path.join(lfw,p)))
	rnd.shuffle(people)
	for person in people:
		g = group(person)
		for name in sorted(os.listdir(os.path.join(lfw,person)))[:MAX_PER_PERSON]:
			if g=="test" and counts[g]>=TEST_FACES:
				break
			with Image.open(os.path.join(lfw,person,name)) as img:
				img = img.convert("L")

			base = name.rsplit(".",1)[0]
			if g=="test":
				img.save(os.path.join(folder(out+"/test_images/faces"),base+".pgm"))
				x,y,side = LFW_FACE
				labels.append("faces/%s.pgm %d %d %d %d" % (base,x,y,x+side,y+side))
			else:
				destiny = folder("%s/%s_images/faces" % (out,g))
				crop_face(img,rnd).save("%s/%s.pgm" % (destiny,base))
				if g=="training":
					crop_face(ImageOps.mirror(img),rnd).save("%s/%s_mirror.pgm" % (destiny,base))
			counts[g]+=1

	with open(out+"/test_images/labels_faces.txt","w") as f:
		f.write("\n".join(labels)+"\n")
	print("photos of faces",counts)

def without_people(tar_path):
	'''Names of the photos whose annotations have no person nor pictures of persons'''
	names = set()
	total = 0
	with tarfile.open(tar_path,"r|gz") as tar:
		for m in tar:
			if m.isfile() and m.name.endswith(".xml"):
				total+=1
				objects = NAME.findall(tar.extractfile(m).read().decode("utf-8","replace"))
				if objects and not any(PEOPLE.search(o) for o in objects):
					names.add(os.path.basename(m.name)[:-4])
	print("photos without people: %d of %d" % (len(names),total))
	return names

def scenes(tar_path,out):
	#The members of the archive are read, and never extracted: their paths are not used
	names = without_people(tar_path)
	counts = {"training":0,"validation":0,"test":0}
	labels = []
	with tarfile.open(tar_path,"r|gz") as tar:
		for m in tar:
			base = os.path.basename(m.name).rsplit(".",1)[0]
			if not m.isfile() or not m.name.lower().endswith(".jpg") or base not in names:
				continue
			g = group(base)
			if g=="test" and counts[g]>=TEST_SCENES:
				continue
			try:
				img = Image.open(io.BytesIO(tar.extractfile(m).read()))
				img.draft("L",(PHOTO_SIDE,PHOTO_SIDE))		#Decodes a smaller version, much faster
				img = img.convert("L")
				img.thumbnail((PHOTO_SIDE,PHOTO_SIDE),Image.Resampling.BOX)
			except OSError as e:
				print("skipped",base,e)
				continue
			if min(img.size)<2*SIZE:
				continue

			safe = "scene_%08x.pgm" % (zlib.crc32(base.encode("utf-8")),)
			if g=="test":
				img.save(os.path.join(folder(out+"/test_images/non_faces"),safe))
				labels.append("non_faces/"+safe)
			else:
				img.save(os.path.join(folder("%s/%s_images/non_faces" % (out,g)),safe))
			counts[g]+=1

	with open(out+"/test_images/labels_non_faces.txt","w") as f:
		f.write("\n".join(labels)+"\n")
	print("photos of scenes",counts)

if __name__=="__main__":
	if len(sys.argv)!=4 or sys.argv[1] not in ("faces","scenes"):
		sys.exit(__doc__)
	(faces if sys.argv[1]=="faces" else scenes)(sys.argv[2],sys.argv[3])
