#coding:utf-8
import contextlib
import io
import json
import os
import tempfile
import unittest

import numpy as np
from PIL import Image

import faces
from faces import cli,photos

SEINFELD = os.path.join(os.path.dirname(os.path.abspath(__file__)),"..","..","..","dataset","samples","raw_validacao_analise","seinfeld.pgm")

#Part of the photo around each person
PEOPLE = {"Kramer":(40,45,170,190),"George":(170,95,290,230),"Elaine":(265,150,385,240),"Jerry":(345,90,480,230)}


def people_photos():
	'''Some photos of each person: the same face with other framing, size, light and noise'''
	rnd = np.random.RandomState(0)
	photos = {}
	with Image.open(SEINFELD) as img:
		img = img.convert("L")
		for person,box in PEOPLE.items():
			photos[person] = []
			for k in range(4):
				dx,dy = rnd.randint(-6,7,2)
				part = np.array(img.crop((box[0]+dx,box[1]+dy,box[2]+dx,box[3]+dy)).resize((260,int(260*(box[3]-box[1])/(box[2]-box[0])))),float)
				part = np.clip(part*rnd.uniform(0.6,1.1)+rnd.normal(0,4,part.shape),0,255).astype(np.uint8)
				photos[person].append(Image.fromarray(part))
	return photos

def run(*argv):
	out,err = io.StringIO(),io.StringIO()
	with contextlib.redirect_stdout(out),contextlib.redirect_stderr(err):
		code = cli.main([str(a) for a in argv])
	return code,out.getvalue(),err.getvalue()


class TestFaces(unittest.TestCase):

	@classmethod
	def setUpClass(cls):
		cls.temporary = tempfile.TemporaryDirectory()
		cls.folder = cls.temporary.name
		for person,images in people_photos().items():
			os.makedirs(os.path.join(cls.folder,"people",person))
			for k,image in enumerate(images):
				image.save(os.path.join(cls.folder,"people",person,"%d.png" % (k,)))
		cls.model = os.path.join(cls.folder,"my.npz")
		cls.enrolled = run("enroll",os.path.join(cls.folder,"people"),"--model",cls.model)

	@classmethod
	def tearDownClass(cls):
		cls.temporary.cleanup()

	def test_enroll(self):
		code,out,err = self.enrolled
		self.assertEqual((code,err),(0,""))
		self.assertIn("4 people saved in %s" % (self.model,),out)
		self.assertIn("refused",out)

	def test_from_python(self):
		people = {p:[os.path.join(self.folder,"people",p,"%d.png" % (k,)) for k in range(4)] for p in PEOPLE}
		people["Elaine"].append(os.path.join(self.folder,"nothing.png"))
		recognizer,counts,skipped = faces.enroll(people)
		#Every photo is either used or skipped, with the reason
		lost = [path for path,_ in skipped]
		self.assertIn(people["Elaine"][-1],lost)
		self.assertEqual(counts,{p:sum(path not in lost for path in people[p]) for p in PEOPLE})
		self.assertGreaterEqual(min(counts.values()),2)
		self.assertEqual(recognizer.threshold,faces.enroll(os.path.join(self.folder,"people"))[0].threshold)

		(box,match),*others = faces.identify(recognizer,people["Jerry"][0])
		self.assertEqual((match.name,others),("Jerry",[]))
		with Image.open(people["Jerry"][0]) as img:
			self.assertEqual(faces.identify(recognizer,np.array(img)),[(box,match)])
		self.assertRaises(faces.PhotoError,faces.identify,recognizer,self.folder+"/nothing.png")

	def test_detect(self):
		drawing = os.path.join(self.folder,"drawn.png")
		code,out,_ = run("detect",SEINFELD,"--draw",drawing)
		self.assertEqual(code,0)
		self.assertGreaterEqual(len(out.splitlines()),4)
		with Image.open(drawing) as a,Image.open(SEINFELD) as b:
			self.assertEqual(a.size,b.size)
			self.assertIn((0,255,0),a.convert("RGB").getdata())

	def test_identify(self):
		code,out,_ = run("identify",SEINFELD,"--model",self.model,"--json","--draw",os.path.join(self.folder,"named.jpg"))
		self.assertEqual(code,0)
		faces = json.loads(out)["faces"]
		for person,(x1,y1,x2,y2) in PEOPLE.items():
			inside = [f for f in faces if x1<f["x"]+f["w"]/2<x2 and y1<f["y"]+f["h"]/2<y2 and f["w"]>40]
			self.assertIn(person,[f["closest"] for f in inside])
		self.assertTrue(all(f["name"] in (None,f["closest"]) for f in faces))

	def test_photo_without_faces(self):
		path = os.path.join(self.folder,"empty.png")
		Image.new("RGB",(200,150),(90,120,40)).save(path)
		self.assertEqual(run("detect",path),(0,"No face was found\n",""))
		self.assertEqual(json.loads(run("identify",path,"--model",self.model,"--json")[1]),{"photo":path,"faces":[]})

	def test_photos_that_cannot_be_used_are_listed(self):
		with tempfile.TemporaryDirectory() as folder:
			for person in ("Kramer","Jerry"):
				os.symlink(os.path.join(self.folder,"people",person),os.path.join(folder,person))
			os.makedirs(os.path.join(folder,"Others"))
			Image.new("L",(100,100)).save(os.path.join(folder,"Others","empty.png"))
			with open(os.path.join(folder,"Others","notes.txt"),"w") as f:
				f.write("not a photo")
			with Image.open(SEINFELD) as img:
				img.save(os.path.join(folder,"Others","group.png"))
			_,_,skipped = photos.enroll(folder)
			self.assertEqual([os.path.basename(p) for p,_ in skipped],["empty.png","group.png","notes.txt"])
			for (_,reason),expected in zip(skipped,("no face","more than one","could not be read")):
				self.assertIn(expected,reason)

	def test_errors_are_explained(self):
		empty = os.path.join(self.folder,"nobody")
		os.makedirs(empty)
		for argv in (("detect","/no/photo.jpg"),("detect",self.model),("identify",SEINFELD,"--model","/no/model"),("identify",SEINFELD,"--model",SEINFELD),
				("enroll",empty,"--model",self.model+"2"),("enroll","/no/folder","--model",self.model+"2"),("detect",SEINFELD,"--draw","/no/folder/x.png")):
			code,out,err = run(*argv)
			self.assertEqual((code,out),(1,""),argv)
			self.assertTrue(err.startswith("faces: ") and "Traceback" not in err)
		self.assertFalse(os.path.exists(self.model+"2"))

	def test_camera_rotation(self):
		path = os.path.join(self.folder,"rotated.jpg")
		with Image.open(SEINFELD) as img:
			exif = Image.Exif()
			exif[0x0112] = 6		#The camera was turned to the side
			img.convert("RGB").rotate(90,expand=True).save(path,exif=exif,quality=95)
		self.assertGreaterEqual(len(run("detect",path)[1].splitlines()),4)


if __name__=="__main__":
	unittest.main()
