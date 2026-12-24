#coding:utf-8
'''
Finds faces in photos and tells whose they are. It is also a program: see faces --help

	import faces
	recognizer,counts,skipped = faces.enroll("people")		#One folder for each person
	recognizer.save("my.npz")
	for box,match in faces.identify(recognizer,"photo.jpg"):
		print(match.name,box.x,box.y)
'''
from .photos import PhotoError,enroll,identify

__all__ = ["PhotoError","enroll","identify"]
