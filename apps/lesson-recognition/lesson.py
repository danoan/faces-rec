#coding:utf-8
'''
What the page of the lesson asks. It runs in the browser, with Pyodide. The mathematics is all in facerec: here there are only
the questions. The page calls ask(name,arguments), both in JSON, and the answer is JSON too. A picture is a list of
grey levels, one row after the other.
'''
import json

import facerec
import numpy as np
from facerec.eigenfaces import average_image

import people

PHOTOS = 5				#Of each person of the database
NEW = range(100,105)	#Other photos of them, and of the strangers, to be recognised

#Two places of the prepared face, one on each cheek, for the lesson that uses only two pixels: row and column
TWO = ((14,5),(14,26))

QUESTIONS = {}
def question(f):
	QUESTIONS[f.__name__] = f
	return f

def ask(name,arguments="[]"):
	return json.dumps(QUESTIONS[name](*json.loads(arguments)))

def whole(photo):
	return (0,0,photo.shape[1],photo.shape[0])

def prepare(photo):
	return facerec.prepare_face(photo,whole(photo))

def flat(image):
	return np.clip(np.rint(image),0,255).astype(int).ravel().tolist()

def image(pixels):
	side = int(round(len(pixels)**0.5))
	return np.array(pixels,np.uint8).reshape(side,side)

def signed(image,most=None):
	'''Positive and negative numbers as greys: the middle grey is zero'''
	return flat(127.5+127.5*image/(most or max(np.abs(image).max(),1e-12)))


class Database():
	def __init__(self):
		self.who = [(p,k) for p in range(people.KNOWN) for k in range(PHOTOS)]
		self.names = [people.NAMES[p] for p,_ in self.who]
		self.faces = [prepare(people.draw(p,k)) for p,k in self.who]
		self.columns = np.array([f.ravel() for f in self.faces],float).T
		self.recognizer = facerec.FaceRecognizer().fit(self.faces,self.names)

db = Database()
yours = None		#The recognizer made with the photos of the user


@question
def start():
	return {"names":people.NAMES,"known":people.KNOWN,"photos":PHOTOS,"faces":[flat(f) for f in db.faces],"new":list(NEW),"side":facerec.FACE_SIZE,
		"used":len(db.recognizer.eigenvalues),"threshold":db.recognizer.threshold}

@question
def draw(person,photo,light=None,power=None):
	'''The photo, and the face prepared for the program'''
	grey = people.draw(person,photo,light,power)
	return {"photo":flat(grey),"face":flat(prepare(grey))}

@question
def difference(a,b):
	'''How different two pictures are, pixel by pixel: the average of the differences'''
	return float(np.abs(np.array(a,float)-np.array(b,float)).mean())

@question
def average(n):
	'''Of the first n faces, in an order that mixes the people'''
	order = [p*PHOTOS+k for k in range(PHOTOS) for p in range(people.KNOWN)]
	return flat(average_image(db.columns[:,order[:n]]))

@question
def minus_average(pixels):
	return signed(np.array(pixels,float)-db.recognizer.average_face.ravel(),200)

@question
def two_pixels():
	'''The two pixels of each face, and the direction that facerec finds'''
	X = np.array([[f[at] for f in db.faces] for at in TWO],float)
	found = facerec.Eigenfaces(X)
	x,y = found.faces[:,0]
	return {"points":X.T.tolist(),"mean":found.mean[:,0].tolist(),"angle":float(np.degrees(np.arctan2(y,x))%180),"places":TWO}

@question
def spread(angle):
	'''How far from their average the faces are, along a line with this angle, and the most that it can be'''
	X = np.array([[f[at] for f in db.faces] for at in TWO],float)
	found = facerec.Eigenfaces(X)
	line = np.array([np.cos(np.radians(angle)),np.sin(np.radians(angle))])
	return {"spread":float(np.sqrt(((X-found.mean).T.dot(line)**2).mean())),"most":float(np.sqrt(found.eigenvalues[0]))}

@question
def eigenfaces():
	r = db.recognizer
	every = facerec.Eigenfaces(db.columns/255).eigenvalues.sum()
	return [{"face":signed(e),"share":float(v/every)} for e,v in zip(r.eigenfaces,r.eigenvalues)]

@question
def mix(amounts):
	'''The average, plus an amount of each of the first eigenfaces. 1 is what is usual among the faces'''
	r = db.recognizer
	n = len(amounts)
	return flat(r.average_face+255*np.tensordot(np.array(amounts)*np.sqrt(r.eigenvalues[:n]),r.eigenfaces[:n],1))

@question
def rebuild(pixels,n):
	face = image(pixels)
	made = db.recognizer.rebuild(face,n)
	return {"face":flat(made),"difference":float(np.abs(made-face).mean())}

@question
def identify(pixels):
	'''The description of the face, the distance to each photo of the database, and who it is'''
	r,face = db.recognizer,image(pixels)
	match = r.identify(face)
	described = r.describe(face)
	return {"name":match.name,"closest":match.closest,"distance":match.distance,"ranking":r.ranking(face),"numbers":described.tolist(),
		"distances":[float(np.linalg.norm(described-r.describe(f))) for f in db.faces]}

def new_photos(first,last):
	return [(p,k,prepare(people.draw(p,k))) for p in range(first,last) for k in NEW]

@question
def ways():
	'''In how many of the new photos of the known people the closest photo is of the right one, comparing in three ways'''
	test = new_photos(0,people.KNOWN)
	Y = np.array([f.ravel() for _,_,f in test],float).T
	plain = facerec.Eigenfaces(db.columns,len(db.recognizer.eigenvalues))
	def right(A,B):
		return sum(db.names[int(np.linalg.norm(A-B[:,[j]],axis=0).argmin())]==people.NAMES[p] for j,(p,_,_) in enumerate(test))
	return {"photos":len(test),"pixels":right(db.columns,Y),"plain":right(plain.project(db.columns),plain.project(Y)),
		"program":sum(db.recognizer.identify(f).closest==people.NAMES[p] for p,_,f in test)}

@question
def tests():
	'''The new photos of everybody, and how far each one is from the closest photo of the database'''
	found = []
	for p,k,face in new_photos(0,len(people.NAMES)):
		m = db.recognizer.identify(face)
		found.append({"person":p,"photo":k,"face":flat(face),"distance":m.distance,"closest":m.closest,"right":m.closest==people.NAMES[p]})
	return found

@question
def best_threshold():
	t = tests()
	return facerec.choose_threshold([(f["distance"],f["right"]) for f in t if f["person"]<people.KNOWN],[f["distance"] for f in t if f["person"]>=people.KNOWN])

#With the photos of the user

@question
def cut(pixels,width):
	'''Prepares a face that was found in a photo. pixels: only the part of the photo where the face is'''
	return flat(prepare(np.array(pixels,np.uint8).reshape(-1,width)))

@question
def learn(faces,names):
	global yours
	yours = None
	try:
		yours = facerec.FaceRecognizer().fit([image(f) for f in faces],names)
	except ValueError as e:
		return {"error":str(e)}
	return {"threshold":yours.threshold,"eigenfaces":[signed(e) for e in yours.eigenfaces[:8]],"average":flat(yours.average_face),
		"used":len(yours.eigenvalues),"known":yours.expected_known,"unknown":yours.expected_unknown}

@question
def who(faces):
	found = []
	for f in faces:
		m = yours.identify(image(f))
		found.append({"name":m.name,"closest":m.closest,"distance":m.distance})
	return found
