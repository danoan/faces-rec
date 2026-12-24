#coding:utf-8
import ctypes
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
APP = os.path.join(HERE,"..")
ROOT = os.path.join(APP,"..","..")
PAGE = os.path.join(ROOT,"docs","lesson")

NUMBERS = ("lesson_sum","lesson_slow_sum","lesson_repeat")				#Return the answer
COUNTS = ("lesson_load","lesson_save","lesson_rounds","lesson_training")

lib = ctypes.CDLL(os.path.join(APP,"build","liblesson.so"))
lib.lesson_out.restype = ctypes.POINTER(ctypes.c_double)
for name in ("lesson_pixels","lesson_draw_face","lesson_draw_other","lesson_draw_picture","lesson_training_image"):
	getattr(lib,name).restype = ctypes.POINTER(ctypes.c_ubyte)
for name in NUMBERS:
	getattr(lib,name).restype = ctypes.c_double

def call(name,*args):
	'''The same as run_page.js, with the code compiled for this computer'''
	if name=="use":
		width,height,pixels = args
		ctypes.memmove(lib.lesson_pixels(width,height),bytes(pixels),width*height)
		lib.lesson_use()
		return None
	f = getattr(lib,name)
	r = f(*[a.encode() if isinstance(a,str) else ctypes.c_double(a) if isinstance(a,float) else a for a in args])
	if name.startswith("lesson_draw"):
		return r[:args[1]*(args[2] if name=="lesson_draw_picture" else args[1])]
	if name=="lesson_training_image":
		return r[:24*24]
	return r if name in NUMBERS+COUNTS else lib.lesson_out()[:r]

def rows(values,n):
	return [values[i:i+n] for i in range(0,len(values),n)]


class TestLesson(unittest.TestCase):

	def picture(self,seed=3,width=200,height=160):
		pixels = call("lesson_draw_picture",seed,width,height,2)
		call("use",width,height,pixels)
		return pixels

	def test_sums(self):
		pixels = [[(3*x+5*y)%10 for x in range(8)] for y in range(8)]
		call("use",8,8,sum(pixels,[]))
		table = rows(call("lesson_table"),8)
		for x,y,w,h in ((0,0,8,8),(2,3,4,2),(7,7,1,1),(0,5,3,3)):
			total = sum(pixels[i][j] for i in range(y,y+h) for j in range(x,x+w))
			corner = lambda i,j: table[i][j] if i>=0 and j>=0 else 0
			self.assertEqual(corner(y+h-1,x+w-1)-corner(y+h-1,x-1)-corner(y-1,x+w-1)+corner(y-1,x-1),total)
			self.assertEqual(call("lesson_sum",x,y,w,h),total)
			self.assertEqual(call("lesson_slow_sum",x,y,w,h),total)
		self.assertEqual(call("lesson_repeat",0,0,1,5,3,20),call("lesson_repeat",1,0,1,5,3,20))

	def test_blocks_cover_the_feature(self):
		for type,(w,h) in enumerate(((8,4),(4,8),(9,4),(4,9),(8,8))):
			blocks = rows(call("lesson_blocks",type,w,h),5)
			cells = [(x+i,y+j) for black,x,y,bw,bh in blocks for i in range(int(bw)) for j in range(int(bh))]
			self.assertEqual(len(cells),w*h)
			self.assertEqual(len(set(cells)),w*h)
			self.assertEqual(set(b[0] for b in blocks),{0,1})
		self.assertEqual(call("lesson_blocks",0,1,5),[])
		self.assertEqual(call("lesson_blocks",7,5,5),[])

	def test_feature(self):
		pixels = call("lesson_draw_face",5,24)
		call("use",24,24,pixels)
		black,white,contrast,value = call("lesson_feature",0,4,6,8,6,0,0,24)
		blocks = rows(call("lesson_blocks",0,8,6),5)
		for wanted,mean in ((1,black),(0,white)):
			_,x,y,w,h = [int(v) for v in next(b for b in blocks if b[0]==wanted)]
			inside = [pixels[(6+y+j)*24+4+x+i] for i in range(w) for j in range(h)]
			self.assertAlmostEqual(mean,sum(inside)/len(inside))
		self.assertAlmostEqual(value,(black-white)/contrast)

		#The light does not change the value
		call("use",24,24,[p//2 for p in pixels])
		self.assertAlmostEqual(call("lesson_feature",0,4,6,8,6,0,0,24)[3],value,delta=0.05)

		for outside in ((0,20,0,8,4,0,0,24),(0,0,0,8,4,1,0,24),(0,0,0,8,4,0,0,12),(0,-1,0,8,4,0,0,24)):
			self.assertEqual(call("lesson_feature",*outside),[])

	def test_best_cut(self):
		n = call("lesson_training",40,40,2)
		self.assertEqual(n,80)
		feature = (1,4,4,16,8)
		threshold,direction,error = call("lesson_best_cut",*feature)

		def mistakes(threshold,direction):
			says = call("lesson_rule",*feature,float(threshold),int(direction))
			return sum((s==1)!=(i<40) for i,s in enumerate(says))
		self.assertAlmostEqual(mistakes(threshold,direction)/n,error)
		for v in call("lesson_values",*feature):
			for d in (1,-1):
				self.assertGreaterEqual(mistakes(v+1e-6,d),mistakes(threshold,direction))

	def test_best_feature(self):
		call("lesson_training",40,40,2)
		n = call("lesson_rounds")
		*best,tried = [int(v) for v in call("lesson_best_feature")]
		self.assertEqual(tried,n)
		self.assertEqual(call("lesson_round")[:5],best)
		self.assertEqual(call("lesson_best_feature")[:5],best)		#Whatever was learned after
		self.assertLess(call("lesson_best_cut",*best)[2],call("lesson_best_cut",1,3,6,18,12)[2])

	def test_list(self):
		every = [tuple(int(v) for v in f) for f in rows(call("lesson_list"),5)]
		self.assertEqual(len(every),4225)		#The page says it
		self.assertEqual(len(set(every)),len(every))
		self.assertEqual(set(f[0] for f in every),set(range(5)))
		for type,x,y,w,h in every:
			self.assertTrue(x>=0 and y>=0 and x+w<=24 and y+h<=24)

		#The ones of the lessons about one rule are part of it, and so are the ones that the cascade chose
		call("lesson_training",40,40,2)
		self.assertIn(tuple(int(v) for v in call("lesson_best_feature")[:5]),every)
		n = call("lesson_load",0,os.path.join(APP,"build","drawings"))
		for stage in range(n):
			for f in rows(call("lesson_stage",0,stage),6):
				self.assertIn(tuple(int(v) for v in f[:5]),every)

		self.assertEqual(min(round(80*call("lesson_best_cut",*f)[2]) for f in every),2)		#The page says it too

	def test_learning(self):
		call("lesson_training",40,40,2)
		self.assertGreater(call("lesson_rounds"),500)
		mistakes = []
		for i in range(10):
			before = call("lesson_weights")
			type,x,y,w,h,threshold,direction,votes,error = call("lesson_round")
			says = call("lesson_rule",*[int(v) for v in (type,x,y,w,h)],threshold,int(direction))
			wrong = [(s==1)!=(i<40) for i,s in enumerate(says)]
			after = call("lesson_weights")
			self.assertAlmostEqual(sum(w for w,bad in zip(before,wrong) if bad),error)
			self.assertAlmostEqual(sum(after),1)
			self.assertTrue(all((a>b)==bad for a,b,bad in zip(after,before,wrong)))	#The ones it got wrong matter more
			mistakes.append(sum((v>=0.5)!=(i<40) for i,v in enumerate(call("lesson_votes"))))
		self.assertGreater(mistakes[0],5)
		self.assertEqual(mistakes[-1],0)

	def test_cascade(self):
		self.assertGreaterEqual(call("lesson_load",0,os.path.join(APP,"build","drawings")),6)
		self.picture(4,320,240)
		scan = rows(call("lesson_scan",0,36),4)
		accepted = [r[:3] for r in rows(call("lesson_find",0,36,1),4)]
		stages = max(r[3] for r in scan)
		self.assertEqual([r[:3] for r in scan if r[3]==stages],accepted)
		self.assertGreaterEqual(len([f for f in rows(call("lesson_find",0,36,0),4) if f[3]>=3]),2)

		for x,y,side,passed in scan[::len(scan)//50]:
			looked = rows(call("lesson_window",0,int(x),int(y),int(side)),2)
			self.assertEqual(sum(votes>=needed for votes,needed in looked),passed)
			self.assertEqual(len(looked),min(passed+1,stages))
		self.assertEqual(call("lesson_window",0,300,0,40),[])

	def test_groups(self):
		call("lesson_load",0,os.path.join(APP,"build","drawings"))
		nested = 0
		for seed in range(4,24):
			self.picture(seed,320,240)
			windows = rows(call("lesson_groups",0,36),4)
			self.assertEqual(sorted(w[:3] for w in windows),sorted(w[:3] for w in rows(call("lesson_find",0,36,1),4)))
			groups = {}
			for w in windows:
				groups.setdefault(w[3],[]).append(w[:3])
			self.assertEqual(list(groups),list(range(len(groups))))

			#The faces are the first window of a group, with as many windows as it has. The other groups are inside of one of them
			firsts = {tuple(g[0]):len(g) for g in groups.values()}
			found = {tuple(f[:3]):f[3] for f in rows(call("lesson_find",0,36,0),4)}
			for box,merged in found.items():
				self.assertEqual(firsts.get(box),merged)
			for x,y,side in set(firsts)-set(found):
				common = lambda a: max(0,min(x+side,a[0]+a[2])-max(x,a[0]))*max(0,min(y+side,a[1]+a[2])-max(y,a[1]))
				self.assertTrue(any(common(f)>0.5*min(side,f[2])**2 for f in found))
				nested += 1
		self.assertGreater(nested,0)
		self.assertEqual(call("lesson_load",0,"/nothing"),-1)
		self.assertEqual(call("lesson_groups",0,36),[])

	def test_same_as_the_library(self):
		sys.path.insert(0,os.path.join(ROOT,"libs","facedetect"))
		import facedetect
		import numpy as np
		self.assertGreater(call("lesson_load",1,facedetect.DEFAULT_CASCADE),5)
		pixels = self.picture(9,320,240)
		found = facedetect.Detector(facedetect.DEFAULT_CASCADE).detect(np.array(pixels,dtype=np.uint8).reshape(240,320),30)
		self.assertEqual(rows(call("lesson_find",1,30,0),4),[[b.x,b.y,b.w,b.windows] for b in found])
		self.assertEqual(call("lesson_load",1,"/nothing"),-1)
		self.assertEqual(call("lesson_find",1,30,0),[])


@unittest.skipUnless(shutil.which("node"),"node is needed to run the file of the page")
class TestPage(unittest.TestCase):

	def test_same_answers(self):
		'''The page calculates the same as the programs'''
		data = os.path.join(ROOT,"libs","facedetect","facedetect","data","cascade_lfw_sun_24x24")
		picture = call("lesson_draw_picture",4,320,240,3)
		features = [(0,4,6,8,6),(1,2,0,20,10),(2,3,3,9,4),(3,8,2,4,12),(4,0,0,24,24)]
		calls = [["lesson_draw_face",s,24] for s in range(8)]+[["lesson_draw_other",s,40] for s in range(20)]+[["lesson_draw_picture",4,320,240,3],
			["use",320,240,picture],["lesson_sum",10,20,30,40],["lesson_slow_sum",10,20,30,40],["lesson_repeat",0,0,0,50,50,100]]
		calls += [["lesson_feature",*f,30,40,50] for f in features]+[["lesson_blocks",f[0],f[3],f[4]] for f in features]
		calls += [["lesson_training",40,40,2]]+[["lesson_training_image",i] for i in (0,39,40,79)]
		calls += [["lesson_values",*f] for f in features]+[["lesson_best_cut",*f] for f in features]+[["lesson_best_feature"],["lesson_list"],["lesson_rounds"]]
		calls += [["lesson_round"],["lesson_weights"],["lesson_votes"]]*12
		calls += [["lesson_load",0,"DRAWINGS"],["lesson_load",1,"FACES"]]
		for c in (0,1):
			calls += [["lesson_stage",c,0],["lesson_window",c,30,40,50],["lesson_scan",c,40],["lesson_find",c,40,0],["lesson_find",c,40,1],["lesson_groups",c,40]]

		paths = {"DRAWINGS":(os.path.join(APP,"build","drawings"),"/drawings"),"FACES":(data,"/faces")}
		use = lambda i: [[paths[a][i] if isinstance(a,str) and a in paths else a for a in c] for c in calls]
		page = self.page(use(1))
		self.compare(calls,[call(*c) for c in use(0)],page())

	def test_trains_the_same_cascade(self):
		calls = [["lesson_train_cascade",1]]+[["lesson_stage",0,i] for i in range(10)]
		page = self.page(calls)
		here = [call(*c) for c in calls]		#At the same time
		page = page()
		self.compare(calls,here,page)
		#And it is the one that the page starts with
		call("lesson_load",0,os.path.join(APP,"build","drawings"))
		self.compare(calls[1:],[call(*c) for c in calls[1:]],page[1:])

	def page(self,calls):
		'''Starts to answer, and returns a function that waits for the answers'''
		answers,questions = tempfile.TemporaryFile("w+"),tempfile.TemporaryFile("w+")
		json.dump(calls,questions)
		questions.seek(0)
		process = subprocess.Popen(["node",os.path.join(HERE,"run_page.js"),os.path.join(PAGE,"lesson.js")],stdin=questions,stdout=answers)
		def wait():
			with answers,questions:
				self.assertEqual(process.wait(),0)
				answers.seek(0)
				return json.load(answers)
		return wait

	def compare(self,calls,here,page):
		self.assertEqual(len(here),len(page))
		for c,a,b in zip(calls,here,page):
			name = str(c)[:80]
			if not isinstance(a,list):
				self.assertEqual(a,b,name)
				continue
			self.assertEqual(len(a),len(b),name)
			for x,y in zip(a,b):
				self.assertAlmostEqual(x,y,delta=1e-9*max(1,abs(x)),msg=name)		#The logarithm can differ in the last digit

	def test_code_is_up_to_date(self):
		made = subprocess.run([sys.executable,os.path.join(APP,"extract_code.py")],capture_output=True,text=True,check=True).stdout
		with open(os.path.join(PAGE,"code.js"),encoding="utf-8") as f:
			self.assertEqual(f.read(),made,"Run: make page")


if __name__=="__main__":
	unittest.main()
