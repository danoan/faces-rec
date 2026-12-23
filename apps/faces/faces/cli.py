#coding:utf-8
import argparse
import json
import sys

import facedetect
import facerec

from . import photos


def positive(text):
	value = int(text)
	if value<1:
		raise argparse.ArgumentTypeError("it has to be at least 1")
	return value

def build_parser():
	parser = argparse.ArgumentParser(prog="faces",description="Finds faces in photos and tells whose they are.")
	commands = parser.add_subparsers(dest="command",required=True,metavar="COMMAND")

	finding = argparse.ArgumentParser(add_help=False)
	finding.add_argument("--min-face",type=positive,metavar="PIXELS",help="side of the smallest face to look for (default: 5%% of the shorter side of the photo)")
	finding.add_argument("--min-windows",type=positive,metavar="N",default=photos.MIN_WINDOWS,help="ignore faces found in fewer windows. More finds fewer faces, with fewer mistakes (default: %(default)s)")

	output = argparse.ArgumentParser(add_help=False)
	output.add_argument("photo")
	output.add_argument("--draw",metavar="FILE",help="save the photo with the faces marked")
	output.add_argument("--json",action="store_true",help="print JSON")

	detect = commands.add_parser("detect",parents=[output,finding],help="find the faces of a photo")
	detect.set_defaults(run=run_detect)

	enroll = commands.add_parser("enroll",parents=[finding],help="learn the faces of some people")
	enroll.add_argument("people",help="folder that has one folder for each person, with their photos inside. The name of the folder is the name of the person")
	enroll.add_argument("--model",required=True,metavar="FILE",help="where to save what was learnt")
	enroll.set_defaults(run=run_enroll)

	identify = commands.add_parser("identify",parents=[output,finding],help="tell who is in a photo")
	identify.add_argument("--model",required=True,metavar="FILE",help="file made by enroll")
	identify.set_defaults(run=run_identify)
	return parser

def describe(box):
	return "x %d y %d w %d h %d" % box[:4]

def show(args,photo,boxes,lines,labels,extra):
	if args.draw:
		photos.draw(photo,boxes,labels,args.draw)
	if args.json:
		faces = [dict(b._asdict(),**e) for b,e in zip(boxes,extra)]
		print(json.dumps({"photo":args.photo,"faces":faces},ensure_ascii=False,indent=2))
	else:
		print("\n".join(lines) if lines else "No face was found")

def run_detect(args):
	photo = photos.read_photo(args.photo)
	boxes = photos.find_faces(facedetect.Detector(),photos.to_grey(photo),args.min_face,args.min_windows)
	show(args,photo,boxes,["%s score %.3f windows %d" % (describe(b),b.score,b.windows) for b in boxes],[""]*len(boxes),[{}]*len(boxes))

def run_enroll(args):
	recognizer,counts,skipped = photos.enroll(args.people,args.min_face,args.min_windows)
	recognizer.save(args.model)

	for path,reason in skipped:
		print("Skipped %s: %s" % (path,reason))
	for person,n in counts.items():
		print("%s: %d photo%s" % (person,n,"" if n==1 else "s"))
	print("%d people saved in %s" % (len(counts),args.model))

	if recognizer.expected_known is None:
		print("How well it works is not known: give more than one photo of each person.")
		return
	print("Tested with these same photos, taking some of them out: it named %.0f%% of the faces of these people right, and refused %.0f%% of the strangers."
		% (100*recognizer.expected_known,100*recognizer.expected_unknown))
	if recognizer.expected_known+recognizer.expected_unknown<1.5:
		print("That is poor. It works better with more photos of each person, looking at the camera and with even light.")

def run_identify(args):
	recognizer = facerec.FaceRecognizer.load(args.model)
	photo = photos.read_photo(args.photo)
	found = photos.identify(recognizer,photos.to_grey(photo),args.min_face,args.min_windows)

	lines = ["%s: %s distance %.3f%s" % (m.name or "unknown",describe(b),m.distance,"" if m.name else " (closest: %s)" % (m.closest,)) for b,m in found]
	show(args,photo,[b for b,_ in found],lines,[m.name or "unknown" for _,m in found],[m._asdict() for _,m in found])

def main(argv=None):
	args = build_parser().parse_args(argv)
	try:
		args.run(args)
	except (photos.PhotoError,facerec.ModelError,facedetect.DetectionError,OSError) as e:
		print("faces: %s" % (e,),file=sys.stderr)
		return 1
	return 0
