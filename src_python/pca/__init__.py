#coding:utf-8
import os
import sys

try:
	import facerec
except ImportError:
	#Not installed with pip: use the one of the repository
	sys.path.append(os.path.join(os.path.dirname(os.path.abspath(__file__)),"..","..","libs","facerec"))
