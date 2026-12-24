#coding:utf-8
import io
import json
import os
import shutil
import signal
import socket
import subprocess
import sys
import tempfile
import time
import unittest
import zipfile

import numpy as np
from PIL import Image

import facedetect

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0,os.path.join(HERE,"..","..","..","libs","facetrain","tests"))
import drawn

from fastapi.testclient import TestClient
from faces_server.app import create_app
from faces_server.store import Store

QUICK = {k:v for k,v in drawn.QUICK.items()}
SLOW = dict(QUICK,stages=100,stage_features=5000,step=1,smallest_feature=2,scenes=3000,false_positives=0.0,stage_false_positives=0.0001)

def png(pixels):
	out = io.BytesIO()
	Image.fromarray(pixels).save(out,"PNG")
	return out.getvalue()

def make_zip(files):
	out = io.BytesIO()
	with zipfile.ZipFile(out,"w") as z:
		for name,content in files.items():
			z.writestr(name,content)
	return out.getvalue()

def drawn_zip(people=60,scenes=20):
	rnd = np.random.default_rng(3)
	files = {"my photos/faces/person%d/%d.png" % (p,i):png(drawn.face(rnd,40)) for p in range(people) for i in range(2)}
	files.update({"my photos/scenes/%d.png" % (i,):png(drawn.scene(rnd)) for i in range(scenes)})
	files["my photos/faces/broken.png"] = b"nothing"
	files["my photos/readme.txt"] = b"not an image"
	return make_zip(files)


class TestServer(unittest.TestCase):

	@classmethod
	def setUpClass(cls):
		cls.folder = tempfile.mkdtemp()
		drawn.dataset(cls.folder+"/there")
		cls.context = TestClient(create_app(Store(cls.folder,{"there":cls.folder+"/there"}),threads=2),base_url="http://localhost")
		cls.http = cls.context.__enter__()

	@classmethod
	def tearDownClass(cls):
		cls.context.__exit__(None,None,None)
		shutil.rmtree(cls.folder)

	def start(self,dataset="there",options=QUICK):
		r = self.http.post("/trainings",json={"dataset":dataset,"options":options})
		self.assertEqual(r.status_code,202,r.text)
		return r.json()["id"]

	def wait(self,id,until=("done","cancelled","failed","interrupted"),seconds=60):
		end = time.monotonic()+seconds
		while time.monotonic()<end:
			t = self.http.get("/trainings/"+id).json()
			if t["state"] in until:
				return t
			time.sleep(0.1)
		self.fail("%s is still %s: %s" % (id,t["state"],t))

	def test_from_photos_to_faces(self):
		r = self.http.post("/datasets",data={"name":"mine"},files={"images":("photos.zip",drawn_zip())})
		self.assertEqual(r.status_code,201,r.text)
		self.assertEqual(r.json()["images"],{"training_faces":48*2*2,"validation_faces":12*2,"training_scenes":16,"validation_scenes":4})
		self.assertEqual([s["file"] for s in r.json()["skipped"]],["faces/broken.png"])
		self.assertLessEqual({"mine","there"},set(d["name"] for d in self.http.get("/datasets").json()))

		id = self.start("mine")
		t = self.wait(id)
		self.assertEqual((t["state"],t["reason"],t["error"]),("done","stages",None))
		self.assertEqual(len(t["stages"]),3)
		self.assertIn(id,[m["id"] for m in self.http.get("/models").json()])
		self.assertIn(id,[t["id"] for t in self.http.get("/trainings").json()])

		r = self.http.get("/models/%s/file" % (id,))
		self.assertTrue(r.content.startswith(b"faces-rec-cascade-2\n"))
		path = self.folder+"/downloaded"
		with open(path,"wb") as f:
			f.write(r.content)

		rnd = np.random.default_rng(8)
		img = drawn.scene(rnd,200,150)
		img[40:88,60:108] = drawn.face(rnd,48)
		r = self.http.post("/models/%s/detect" % (id,),params={"min_face":40,"min_windows":1},files={"photo":("p.png",png(img))})
		self.assertEqual(r.status_code,200,r.text)
		self.assertEqual((r.json()["width"],r.json()["height"]),(200,150))
		self.assertTrue(any(abs(b["x"]-60)<=12 and abs(b["y"]-40)<=12 for b in r.json()["faces"]))
		self.assertEqual([tuple(b.values()) for b in r.json()["faces"]],[tuple(b) for b in facedetect.Detector(path).detect(img,40)])

	def test_events(self):
		id = self.start()
		events = []
		with self.http.stream("GET","/trainings/%s/events" % (id,)) as r:
			self.assertTrue(r.headers["content-type"].startswith("text/event-stream"))
			for block in "".join(r.iter_text()).strip().split("\n\n"):
				name,data = block.split("\n")
				events.append((name[7:],json.loads(data[6:])))
		self.assertEqual([d["number"] for n,d in events if n=="stage"],[0,1,2])
		self.assertEqual(events[-1][0],"end")
		self.assertEqual(events[-1][1],self.http.get("/trainings/"+id).json())
		self.assertEqual(self.http.get("/trainings/nothing/events").status_code,404)

	def test_cancel(self):
		first,second = self.start(options=SLOW),self.start(options=SLOW)
		self.wait(first,("running",))
		self.assertEqual(self.http.get("/trainings/"+second).json()["state"],"queued")

		self.assertEqual(self.http.post("/trainings/%s/cancel" % (second,)).json()["state"],"cancelled")
		self.assertEqual(self.http.post("/trainings/%s/cancel" % (first,)).status_code,202)
		t = self.wait(first)
		self.assertEqual(t["state"],"cancelled")
		self.assertEqual(self.http.post("/trainings/%s/cancel" % (first,)).status_code,409)
		if not t["stages"]:
			self.assertEqual(self.http.get("/models/%s/file" % (first,)).status_code,409)

		self.assertEqual(self.wait(self.start())["state"],"done")		#The next one runs

	def test_failure_is_told(self):
		folder = self.folder+"/dataset/uploads/spoiled"
		drawn.dataset(folder,(10,5),(2,2))
		with open(folder+"/training_images/faces/3.png","wb") as f:
			f.write(b"nothing")
		t = self.wait(self.start("spoiled"))
		self.assertEqual(t["state"],"failed")
		self.assertIn("could not be read",t["error"])
		shutil.rmtree(folder)

	def test_bad_requests(self):
		post = lambda **json: self.http.post("/trainings",json=json).status_code
		self.assertEqual(post(dataset="nothing"),404)
		self.assertEqual(post(dataset="../../etc"),404)
		self.assertEqual(post(dataset="there",options={"stages":0}),422)
		self.assertEqual(post(dataset="there",options={"dataset_folder":"/"}),422)
		self.assertEqual(post(dataset="there",threads=3),422)
		for path in ("/trainings/nothing","/models/nothing/file","/models/..%2f..%2fetc/file","/trainings/%2e%2e"):
			self.assertEqual(self.http.get(path).status_code,404,path)
		self.assertEqual(self.http.post("/models/default/detect",files={"photo":("p.png",b"nothing")}).status_code,422)
		self.assertEqual(self.http.post("/trainings/nothing/cancel").status_code,404)

	def test_bad_datasets(self):
		def send(content,name="bad"):
			return self.http.post("/datasets",data={"name":name},files={"images":("i.zip",content)})
		rnd = np.random.default_rng(0)
		face,scene = png(drawn.face(rnd)),png(drawn.scene(rnd))
		self.assertEqual(send(b"not a zip").status_code,422)
		self.assertIn("called scenes",send(make_zip({"faces/a.png":face,"faces/b.png":face})).json()["detail"])
		self.assertIn("2 people",send(make_zip({"faces/a/1.png":face,"faces/a/2.png":face,"scenes/1.png":scene,"scenes/2.png":scene})).json()["detail"])
		self.assertEqual(send(b"",name="../out").status_code,422)
		self.assertEqual(send(b"",name="there").status_code,409)
		self.assertFalse(os.path.exists(self.folder+"/dataset/uploads/bad"))

		#Names that try to leave the folder are only names
		r = send(make_zip({"faces/../../../../x/1.png":face,"faces/b.png":face,"/scenes/../1.png":scene,"scenes/2.png":scene}),"tricky")
		self.assertEqual(r.status_code,201,r.text)
		inside = [os.path.relpath(os.path.join(p,f),self.folder+"/dataset/uploads/tricky") for p,_,files in os.walk(self.folder+"/dataset/uploads/tricky") for f in files]
		self.assertEqual(len(inside),3+2)
		self.assertFalse(os.path.exists(self.folder+"/x"))

	def test_other_sites(self):
		request = {"dataset":"there","options":QUICK}
		self.assertEqual(self.http.post("/trainings",json=request,headers={"Origin":"http://example.com"}).status_code,403)
		self.assertEqual(self.http.get("/trainings",headers={"Host":"example.com"}).status_code,400)
		self.assertEqual(self.http.post("/trainings",json=dict(request,dataset="nothing"),headers={"Origin":"http://localhost"}).status_code,404)

	def test_too_large(self):
		self.assertEqual(self.http.post("/trainings",content=b" "*200000).status_code,413)
		self.assertEqual(self.http.post("/models/default/detect",headers={"Content-Length":"99999999999"},content=b"x").status_code,413)

	def test_openapi(self):
		paths = self.http.get("/openapi.json").json()["paths"]
		for path in ("/datasets","/trainings","/trainings/{id}","/trainings/{id}/events","/trainings/{id}/cancel","/models","/models/{id}/file","/models/{id}/detect"):
			self.assertIn(path,paths)
		self.assertIn("swagger",self.http.get("/docs").text.lower())


class TestProcess(unittest.TestCase):
	'''The real program, started and stopped'''

	def test_stops_in_order(self):
		folder = tempfile.mkdtemp()
		try:
			drawn.dataset(folder+"/there")
			with socket.socket() as s:
				s.bind(("127.0.0.1",0))
				port = s.getsockname()[1]
			command = [sys.executable,"-m","faces_server","--folder",folder,"--dataset","there="+folder+"/there","--port",str(port),"--threads","1"]
			import httpx
			url = "http://127.0.0.1:%d" % (port,)

			def started():
				process = subprocess.Popen(command,stdout=subprocess.DEVNULL)
				for i in range(200):
					if process.poll() is not None:
						break
					try:
						httpx.get(url+"/models")
						return process
					except httpx.ConnectError:
						time.sleep(0.1)
				process.kill()
				self.fail("The service did not start")

			process = started()
			try:
				id = httpx.post(url+"/trainings",json={"dataset":"there","options":SLOW}).json()["id"]
				while httpx.get(url+"/trainings/"+id).json()["state"]!="running":
					time.sleep(0.1)
				process.send_signal(signal.SIGINT)
				process.wait(40)
				self.assertEqual(Store(folder).training(id)["state"],"interrupted")
			finally:
				process.kill()
				process.wait()

			#Killed without a chance to finish: the training stops by itself, and the next service tells what happened
			process = started()
			try:
				id = httpx.post(url+"/trainings",json={"dataset":"there","options":SLOW}).json()["id"]
				while httpx.get(url+"/trainings/"+id).json()["state"]!="running":
					time.sleep(0.1)
			finally:
				process.kill()
				process.wait()
			for i in range(100):
				if subprocess.run(["pgrep","-f","faces_server.worker "+folder],stdout=subprocess.DEVNULL).returncode!=0:
					break
				time.sleep(0.1)
			else:
				self.fail("The training is still running")
			process = started()
			self.assertIn(httpx.get(url+"/trainings/"+id).json()["state"],("cancelled","interrupted"))
			process.send_signal(signal.SIGINT)
			process.wait(40)
		finally:
			shutil.rmtree(folder)


if __name__=="__main__":
	unittest.main()
