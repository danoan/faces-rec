#coding:utf-8

import numpy as np

from . import imglib

def to_columns(paths):
	'''Reads the images and returns a matrix that has one of them in each column'''
	return np.array( [imglib.read_rvector(p) for p in paths],dtype=np.float64 ).T

'''
Given a folder with the files img_1.jpg to img_n.jpg, returns the matrix of image columns
'''
def create_image_database(folder,n):
	return to_columns( ["%s/img_%d.jpg" % (folder,k) for k in range(1,n+1)] )


'''
Read all the images following the original file hierarchy 
from the AT&T Database
	att_faces
		s1
			1.pgm
			2.pgm
			...
		s2
			1.pgm
			2.pgm
			...
p: number of subjects
n: number of images per subject
tl: list of image indexes. These ones will not be use as the database, 
	but as the test database
'''
def create_image_database_2(folder,p,n,tl):
	X,Y,_,_ = create_image_database_3(folder,n,range(1,p+1),[],tl)
	return X,Y

'''
	n: Number of image per person
	p_db: List of people indexes presented at the database
	p_uk: List of people indexes will not be at the database
	tl: List of image indexes (for all database people) that it will be used
		as test images
	skip: List of image indexes (for all database people) that are not used at all

	Return
	X: Database image column vectors
	Y: Test image column vectors
	metadb: What each column of X is
	rtcl: Recognition Test Cases List, what each column of Y is
'''
def create_image_database_3(folder,n,p_db,p_uk,tl,skip=()):
	metadb = []
	rtcl = []

	#Database People
	for p in p_db:
		for k in range(1,n+1):
			f_str = "%s/s%d/%d.pgm" % (folder,p,k)
			if k in skip:
				continue
			elif k in tl:
				rtcl.append( create_rtc(ti=f_str,po=p,ii=k,uk=False) )
			else:
				metadb.append( create_metadb(im=f_str,po=p,ii=k) )

	#Unknown People
	for p in p_uk:
		for k in range(1,n+1):
			f_str = "%s/s%d/%d.pgm" % (folder,p,k)
			rtcl.append( create_rtc(ti=f_str,po=p,ii=k,uk=True) )

	X = to_columns( [m["image_name"] for m in metadb] )
	Y = to_columns( [r["test_image"] for r in rtcl] )
	return X,Y,metadb,rtcl


def create_rtc(ti=None,mi=None,po=None,pi=None,ii=None,di=None,uk=None,vc=None):
	return {"test_image":ti,"match_image":mi,"person_owner":po,"person_identified":pi,"image_index":ii,"distance":di,"unknown":uk,"vector":vc}

def create_metadb(im=None,po=None,ii=None):
	return {"image_name":im,"person_owner":po,"image_index":ii}
