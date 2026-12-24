#coding:utf-8
import glob
import json
import os
import re
import subprocess
import sys
import tempfile
import unittest

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [os.path.join(HERE,".."),os.path.join(HERE,"..","..","..","libs","facerec")]
import facerec
import lesson
import page_files
import people

def ask(name,*args):
	return json.loads(lesson.ask(name,json.dumps(args)))

class TestLesson(unittest.TestCase):
	'''What the page says has to be true for these drawings'''

	def test_drawings(self):
		self.assertEqual(len(set(people.NAMES)),20)
		np.testing.assert_array_equal(people.draw(3,1),people.draw(3,1))
		self.assertGreater(np.abs(people.draw(3,1).astype(int)-people.draw(3,2)).mean(),1)
		start = ask("start")
		self.assertEqual((len(start["faces"]),len(start["faces"][0]),start["used"]),(60,1024,27))

	def test_the_amount_of_light_and_its_side(self):
		def same_is_closer(which,side,power):
			right = 0
			for p in range(12):
				a,same,other = [ask("draw",*args)[which] for args in ((p,0,0,1),(p,1,side,power),((p+5)%12,1,0,1))]
				right += ask("difference",a,same)<ask("difference",a,other)
			return right
		self.assertLessEqual(same_is_closer("photo",0,0.45),3)
		self.assertGreaterEqual(same_is_closer("face",0,0.45),11)
		self.assertLessEqual(same_is_closer("face",-0.9,1),4)		#This is not solved by preparing the face

	def test_average(self):
		self.assertEqual(ask("average",1),ask("start")["faces"][0])
		np.testing.assert_allclose(ask("average",60),lesson.db.recognizer.average_face.ravel(),atol=0.51)

	def test_direction(self):
		found = ask("two_pixels")
		best = ask("spread",found["angle"])
		self.assertAlmostEqual(best["spread"],best["most"])
		self.assertTrue(all(ask("spread",a)["spread"]<=best["most"] for a in range(0,180,5)))
		self.assertLess(ask("spread",found["angle"]+90)["spread"],best["most"]/3)
		self.assertTrue(110<found["angle"]<160)		#When one cheek is lighter, the other is darker

	def test_eigenfaces(self):
		shares = [e["share"] for e in ask("eigenfaces")]
		self.assertEqual(shares,sorted(shares,reverse=True))
		self.assertTrue(0.9<sum(shares)<1)
		#The first one is the side of the light: one half is light, and the other is dark
		first = np.array(ask("eigenfaces")[0]["face"]).reshape(32,32)
		self.assertGreater(abs(first[:,:12].mean()-first[:,20:].mean()),60)
		self.assertEqual(ask("mix",[0,0,0]),lesson.flat(lesson.db.recognizer.average_face))

	def test_rebuild(self):
		def left(person):
			return np.mean([ask("rebuild",ask("draw",person,k)["face"],27)["difference"] for k in lesson.NEW])
		known,strangers = np.mean([left(p) for p in range(12)]),np.mean([left(p) for p in range(12,20)])
		self.assertLess(known,strangers*0.85)

	def test_identify(self):
		answer = ask("identify",ask("start")["faces"][7])
		self.assertEqual((answer["name"],answer["ranking"][0][0]),("Kim","Kim"))
		self.assertAlmostEqual(answer["distances"][7],0,places=5)
		self.assertAlmostEqual(answer["distance"],min(answer["distances"]))
		self.assertEqual(len(answer["numbers"]),27)

		#The page says that, with the drawings, the three ways do about the same
		ways = ask("ways")
		self.assertEqual(ways["photos"],60)
		self.assertTrue(all(45<=ways[w]<=55 for w in ("pixels","plain","program")),ways)

	def test_strangers(self):
		tests,best = ask("tests"),ask("best_threshold")
		self.assertEqual([sum(t["person"]<12 for t in tests),sum(t["person"]>=12 for t in tests)],[60,40])
		def score(line):
			return sum(t["right"] and t["distance"]<=line for t in tests if t["person"]<12)/60+sum(t["distance"]>line for t in tests if t["person"]>=12)/40
		self.assertTrue(all(score(line)<=score(best)+1e-9 for line in np.linspace(0,1.5,200)))
		self.assertLess(score(best),1.95)		#There is no line without mistakes

	def test_photos_of_the_user(self):
		self.assertIn("two people",ask("learn",[ask("start")["faces"][0]],["Alex"])["error"])
		faces = [ask("cut",ask("draw",p,k)["photo"],96) for p in (0,1,2) for k in range(4)]
		self.assertEqual(faces[0],ask("draw",0,0)["face"])
		made = ask("learn",faces,[n for n in ("Zoé","Bia","<b>") for _ in range(4)])
		self.assertNotIn("error",made)
		self.assertEqual([m["name"] for m in ask("who",[faces[0],faces[5],faces[11]])],["Zoé","Bia","<b>"])


class TestPage(unittest.TestCase):

	def test_same_answers_in_the_browser(self):
		face = ask("draw",3,101)["face"]
		questions = [["start"],["draw",3,101],["draw",5,1,-0.5,1.2],["average",7],["two_pixels"],["spread",30],["eigenfaces"],["mix",[1,-2,0.5]],["rebuild",face,9],
			["identify",face],["ways"],["tests"],["best_threshold"],["learn",ask("start")["faces"][:15],["a"]*5+["b"]*5+["c"]*5],["who",[face]]]
		here = [ask(*q) for q in questions]
		for name in page_files.DOWNLOADS:
			folder = os.path.dirname(page_files.download(name))
		node = os.environ.get("NODE") or next(iter(sorted(glob.glob(os.path.expanduser("~/emsdk/node/*/bin/node")),reverse=True)),"node")
		with tempfile.TemporaryDirectory() as temporary:
			program = os.path.join(temporary,"program.js")
			with open(program,"w",encoding="utf-8") as f:
				f.write(page_files.program())
			done = subprocess.run([node,os.path.join(HERE,"run_page.mjs"),folder,program],input=json.dumps(questions),capture_output=True,text=True,timeout=100)
		self.assertEqual(done.returncode,0,done.stderr[-3000:])
		for question,a,b in zip(questions,here,json.loads(done.stdout)):
			self.same(a,b,question[0])

	def same(self,a,b,where):
		self.assertEqual(type(a) in (int,float),type(b) in (int,float),where)
		if isinstance(a,dict):
			self.assertEqual(sorted(a),sorted(b),where)
			for k in a:
				self.same(a[k],b[k],where+"."+k)
		elif isinstance(a,list):
			self.assertEqual(len(a),len(b),where)
			for x,y in zip(a,b):
				self.same(x,y,where)
		elif isinstance(a,float):
			self.assertAlmostEqual(a,b,places=6,msg=where)
		elif type(a) is int:
			self.assertLessEqual(abs(a-b),1,where)		#A grey level can be rounded to the other side
		else:
			self.assertEqual(a,b,where)

	def test_the_same_rule_for_the_main_face(self):
		page,program = page_files.read("docs-recognition/lesson/app.js"),page_files.read("apps/faces/faces/photos.py")
		for name in ("MIN_WINDOWS","SMALLEST_FACE","MAX_SECOND_FACE"):
			values = [re.search(name+r" = ([\d.]+)",text).group(1) for text in (page,program)]
			self.assertEqual(*values,name)

	def test_pieces_of_code(self):
		for pieces in page_files.PIECES.values():
			for p in pieces:
				self.assertIn("def ",page_files.piece(*p)["text"])

	def test_only_the_right_files_are_used(self):
		with tempfile.TemporaryDirectory() as folder:
			with open(os.path.join(folder,"pyodide.js"),"w") as f:
				f.write("something else")
			before = page_files.PYODIDE
			page_files.PYODIDE = "file://"+folder+"/"
			try:
				self.assertRaises(SystemExit,page_files.download,"pyodide.js",folder)
			finally:
				page_files.PYODIDE = before


if __name__=="__main__":
	unittest.main()
