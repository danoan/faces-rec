#coding:utf-8
'''
Adds to the site of the recognition what its lesson needs, and that is not in docs-recognition/lesson. MkDocs calls it: see hooks,
in mkdocs-recognition.yml.

	program.js		the code of libs/facerec, people.py and lesson.py, to run in the page, and the pieces that it shows
	detector.js		the C++ detector, and base.css, the style: the ones of the other lesson, docs/lesson
	pyodide/		Python for the browser, with numpy and Pillow. Downloaded once to build/pyodide, and always checked
'''
import ast
import hashlib
import json
import os
import time
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE,"..","..")

PYODIDE = "https://cdn.jsdelivr.net/pyodide/v314.0.8/full/"
#sha256 of each file. To change the version, change all of them
DOWNLOADS = {
	"pyodide.js":"d4e1e0f06c29162eadf0c3f323c746884242b257d1faa94760442a4ac929e9a1",
	"pyodide.asm.mjs":"22514b8be6980e28a02c8b1d6387ce8dfe666fc4edf8d547cff5dce29ff4d972",
	"pyodide.asm.wasm":"e14d49ceca9b4a0e274ea918f3a898de2d3880b6e5573a6cfe1a2267ecc70329",
	"python_stdlib.zip":"2bd3394a145bfbbe5bbc9d9d6ab9136abbb986c6fef6c142b3a2962227aa5c28",
	"pyodide-lock.json":"5dc2fc119108bc148c7457dc86e7675b5c87e1cafd420b9c34c1eaef7b36c010",
	"numpy-2.4.6-cp314-cp314-pyemscripten_2026_0_wasm32.whl":"a292c1f5d7d8a2208cd5e94fc467604c131cabcd2fc14fed6eefde121e7fabdf",
	"pillow-12.2.0-cp314-cp314-pyemscripten_2026_0_wasm32.whl":"e29838b7a756e4ee0f27a9cfa9a387ee0dfa2e9dd44be2dd595130b9f9d93ac3"
}

FACEREC = "libs/facerec/facerec/"
MODULES = {"facerec/"+n:FACEREC+n for n in ("__init__.py","eigenfaces.py","prepare.py","recognizer.py")}
MODULES.update({n:"apps/lesson-recognition/"+n for n in ("people.py","lesson.py")})

#Of each lesson: file, and name of the function, or of the class
PIECES = {
	"pixels":[(FACEREC+"prepare.py","prepare_face")],
	"average":[(FACEREC+"eigenfaces.py","average_image")],
	"direction":[(FACEREC+"eigenfaces.py","Eigenfaces"),(FACEREC+"eigenfaces.py","find_all_heigen")],
	"eigenfaces":[(FACEREC+"recognizer.py","FaceRecognizer.eigenfaces")],
	"rebuild":[(FACEREC+"recognizer.py","FaceRecognizer.rebuild")],
	"compare":[(FACEREC+"recognizer.py","_Space"),(FACEREC+"recognizer.py","FaceRecognizer.identify")],
	"strangers":[(FACEREC+"eigenfaces.py","choose_threshold")],
	"yours":[("apps/faces/faces/photos.py","main_face"),("apps/faces/faces/photos.py","identify")]
}

def read(path):
	with open(os.path.join(ROOT,path),encoding="utf-8") as f:
		return f.read()

def piece(path,name):
	text = read(path)
	node = ast.parse(text)
	for part in name.split("."):
		found = [n for n in node.body if getattr(n,"name",None)==part]
		if len(found)!=1:
			raise SystemExit("%s has %d things called %s" % (path,len(found),name))
		node = found[0]
	lines = text.split("\n")[node.lineno-1:node.end_lineno]
	margin = len(lines[0])-len(lines[0].lstrip("\t"))
	return {"file":path,"line":node.lineno,"text":"\n".join(l[margin:] for l in lines).replace("\t","    ")}

def program():
	return "//Made by apps/lesson-recognition/page_files.py, from the Python code\nconst PROGRAM = %s;\nconst CODE = %s;\n" % (
		json.dumps({name:read(path) for name,path in MODULES.items()}),json.dumps({lesson:[piece(*p) for p in pieces] for lesson,pieces in PIECES.items()}))

def download(name,folder=os.path.join(HERE,"build","pyodide")):
	'''Returns the path of the file, that is downloaded only the first time'''
	path = os.path.join(folder,name)
	right = lambda content: hashlib.sha256(content).hexdigest()==DOWNLOADS[name]
	if os.path.isfile(path):
		with open(path,"rb") as f:
			if right(f.read()):
				return path
	os.makedirs(folder,exist_ok=True)
	for tries in range(3):
		try:
			with urllib.request.urlopen(PYODIDE+name,timeout=60) as r:
				content = r.read()
			break
		except OSError as e:
			if tries==2:
				raise SystemExit("%s could not be downloaded, and the lesson needs it: %s" % (PYODIDE+name,e))
			time.sleep(3)
	if not right(content):
		raise SystemExit("%s is not the file that was expected. It will not be used" % (PYODIDE+name,))
	with open(path+".part","wb") as f:
		f.write(content)
	os.replace(path+".part",path)
	return path

def on_files(files,config):
	from mkdocs.structure.files import File
	files.append(File.generated(config,"lesson/program.js",content=program()))
	for name,path in (("detector.js","docs/lesson/lesson.js"),("base.css","docs/lesson/style.css")):
		files.append(File.generated(config,"lesson/"+name,abs_src_path=os.path.abspath(os.path.join(ROOT,path))))
	for name in DOWNLOADS:
		files.append(File.generated(config,"lesson/pyodide/"+name,abs_src_path=download(name)))
	return files

def on_serve(server,config,builder):
	#So that a change in the code is seen right away, as in the pages
	for path in list(MODULES.values())+["docs/lesson/style.css"]:
		server.watch(os.path.join(ROOT,path))
