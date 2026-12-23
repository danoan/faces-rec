#coding:utf-8
'''
Measures the whole program, from the photo to the name, on a folder that has one folder for each person:

	python3 apps/faces/evaluate.py FOLDER [--only-lfw-test] [--people 20] [--photos 5] [--repeat 20]

Several times, it draws who is in the database and which photos are enrolled. The other photos of these people have
to be named, and the ones of everybody else refused. --only-lfw-test leaves out the people of LFW that were used to
train the detector or to choose how faces are compared.
'''
import argparse
import os
import sys
from concurrent.futures import ProcessPoolExecutor

import numpy as np

import facedetect
import facerec
from faces import photos

_detector = None

def prepare(path):
	'''The main face of the photo, or None'''
	global _detector
	_detector = _detector or facedetect.Detector()
	try:
		grey = photos.to_grey(photos.read_photo(path))
		return facerec.prepare_face(grey,photos.main_face(photos.find_faces(_detector,grey)))
	except photos.PhotoError:
		return None

def main():
	parser = argparse.ArgumentParser(description=__doc__,formatter_class=argparse.RawDescriptionHelpFormatter)
	parser.add_argument("folder")
	parser.add_argument("--only-lfw-test",action="store_true")
	parser.add_argument("--people",type=int,default=20)
	parser.add_argument("--photos",type=int,default=5)
	parser.add_argument("--repeat",type=int,default=20)
	parser.add_argument("--max-photos",type=int,default=12,help="of each person")
	args = parser.parse_args()

	files = {}
	for person,path in photos.read_people(args.folder):
		files.setdefault(person,[]).append(path)
	if args.only_lfw_test:
		sys.path.append(os.path.join(os.path.dirname(os.path.abspath(__file__)),"..","training"))
		from prepare_dataset import group
		files = {p:f for p,f in files.items() if group(p)=="test"}
	files = {p:f[:args.max_photos] for p,f in files.items() if len(f)>args.photos}

	jobs = [(p,f) for p in files for f in files[p]]
	faces = {}
	with ProcessPoolExecutor(max(1,(os.cpu_count() or 2)-1)) as pool:
		for (person,_),face in zip(jobs,pool.map(prepare,[f for _,f in jobs],chunksize=8)):
			if face is not None:
				faces.setdefault(person,[]).append(face)
	usable = sum(len(f) for f in faces.values())
	print("%d people. One main face was found in %d of %d photos" % (len(files),usable,len(jobs)))

	faces = {p:f for p,f in faces.items() if len(f)>args.photos}
	if len(faces)<=args.people:
		sys.exit("Only %d people have more than %d usable photos, and some have to be strangers" % (len(faces),args.photos))

	rows = []
	for seed in range(args.repeat):
		rnd = np.random.RandomState(seed)
		people = [sorted(faces)[i] for i in rnd.permutation(len(faces))]
		db,names,tests = [],[],[]
		for person in people[:args.people]:
			order = rnd.permutation(len(faces[person]))
			db += [faces[person][i] for i in order[:args.photos]]
			names += [person]*args.photos
			tests += [(faces[person][i],person) for i in order[args.photos:]]
		recognizer = facerec.FaceRecognizer().fit(db,names)

		known = [(recognizer.identify(f),person) for f,person in tests]
		strangers = [recognizer.identify(f) for person in people[args.people:] for f in faces[person]]
		rows.append( (np.mean([m.closest==p for m,p in known]),np.mean([m.name==p for m,p in known]),
			np.mean([m.name not in (None,p) for m,p in known]),np.mean([m.name is None for m,_ in known]),
			np.mean([m.name is None for m in strangers]),recognizer.expected_known,recognizer.expected_unknown) )

	r = 100*np.mean(rows,axis=0)
	print("%d people with %d photos each, average of %d draws" % (args.people,args.photos,args.repeat))
	print("The closest person is the right one: %.0f%%" % (r[0],))
	print("Known people: %.0f%% named right, %.0f%% given the name of somebody else, %.0f%% said to be unknown" % tuple(r[1:4]))
	print("Strangers: %.0f%% refused" % (r[4],))
	print("What enroll said to expect: %.0f%% named right, %.0f%% of the strangers refused" % (r[5],r[6]))

if __name__=="__main__":
	main()
