#coding:utf-8
'''
Tells whose face it is (eigenfaces).

	import facerec
	faces = [facerec.prepare_face(grey,box) for grey,box in ...]		#box: x, y, w, h of the face in the photo
	recognizer = facerec.FaceRecognizer().fit(faces,names)
	recognizer.save("my.npz")

	match = facerec.FaceRecognizer.load("my.npz").identify( facerec.prepare_face(grey,box) )
	print(match.name,match.distance)		#The name is None for somebody that is not in the database
'''
from .eigenfaces import Eigenfaces,choose_threshold
from .prepare import FACE_SIZE,prepare_face
from .recognizer import FaceRecognizer,Match,ModelError

__all__ = ["Eigenfaces","FACE_SIZE","FaceRecognizer","Match","ModelError","choose_threshold","prepare_face"]
