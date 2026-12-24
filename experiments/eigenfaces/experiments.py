#coding:utf-8
#!/usr/bin/python

from . import imglib,misc,mathlib,config

class Experiment():
	def setup(self):
		pass

	def run(self):
		pass

	def match_images(self,db_name,np,Px,Py,len_test_imgs=2,owners=None):
		"""
			db_name: Name of the image Database
			np: Number of images per unique person
			Px: Database Images Projected on to the eigenspace
			Py: Test Images Projected on to the eigenspace
			owners: Person of each test image. If None, each person has len_test_imgs images, one after the other
		"""

		correct = 0
		print("Match Images Test for database: %s" % (db_name,))
		for cy in range(0,Py.shape[1]):
			min_im,_ = self.closest(Px,Py[:,cy])
			owner = owners[cy] if owners else cy//len_test_imgs+1
			identified = min_im//np+1

			if owner==identified:
				correct+=1
			print("Image %d (%d) : Closest one: Person %d" % (cy+1,owner,identified))

		rate_correct = 1.0*correct/Py.shape[1]
		print("Correct: %.2f \n Incorrect: %.2f" % (rate_correct,1-rate_correct))
		return rate_correct

	def closest(self,Px,y):
		"""Index of the column of Px that is the closest to y, and its distance"""
		distances = [mathlib.get_distance(Px[:,cx],y) for cx in range(0,Px.shape[1])]
		min_im = min(range(0,len(distances)),key=distances.__getitem__)
		return min_im,distances[min_im]

	def match_rtcl(self,metadb,rtcl,Px):
		"""
			metadb: What each column of Px is
			rtcl: Test cases. The vector of each one is its image projected on to the eigenspace
			Px: Database Images Projected on to the eigenspace
		"""
		for rtc in rtcl:
			min_im,min_d = self.closest(Px,rtc["vector"])
			rtc["match_image"] = metadb[min_im]["image_name"]
			rtc["person_identified"] = metadb[min_im]["person_owner"]
			rtc["distance"] = min_d

		return rtcl		


class Experiment1(Experiment):
	"""
		my_database folder contains 6 images from 2 different people.
		The four first files are 2 different images of these 2 people, and are used as database.
		The other 2 files are 1 different image of each person, and are used as a test.

		In these experiment, both the images in the database and not in tha database are used in 
		the test.
	"""
	def setup(self):
		self.Y = misc.create_image_database("%s/samples/my_database" % (config.DATASET_PATH,),6)		#Test Matrix of Image Column Vectors
		self.X =  misc.create_image_database("%s/samples/my_database" % (config.DATASET_PATH,),4)		#Database Matrix of Image Column Vectors		
		return self

	def run(self):
		Px,Py = mathlib.run_PCA(self.X,self.Y)
		self.rate = self.match_images("my_database",2,Px,Py,owners=[1,1,2,2,1,2])
		return self


class Experiment2(Experiment):
	"""
		All the images in the ATT database are included in the database (except the ones in the tl list, which
		are used in the test). At the end, all the test images are tested against the database.
		Example:
			The ATT database is composed by 40 different people, each one has 10 images.
			tl = [3,7]
			TestImages = [i1,i2,...i80]
			i0,i1 are the images with index 3 and 7 from the person 1
			i2,i3 are the images with index 3 and 7 from the person 2
			....

	"""
	def setup(self):
		self.tl = [3,7]		#Image Indexes from each person used as Test (not included in the database)
		self.ni = 10		#Number of Images per person 
		self.X,self.Y = misc.create_image_database_2( "%s/att_faces" % (config.DATASET_PATH,),40,self.ni,self.tl)
		return self

	def run(self):
		Px,Py = mathlib.run_PCA(self.X,self.Y)
		self.match_images("att_database",self.ni-len(self.tl),Px,Py)
		return self


class Experiment3(Experiment):
	"""
		Some people are not in the database, and should be said to be unknown: the ones whose distance to the
		closest image is above a threshold. The threshold is chosen with some people (p_cal) and one image of
		each person of the database (cl), and tested with other people (p_uk) and other images (tl).
	"""
	N_EIGENFACES = 20

	def setup(self):
		p_uk = [7,13,19,23,31]		#People indexes that will not be in database
		p_cal = [3,11,17,27,37]		#Nor will these, used to choose the threshold
		p_db = [p for p in range(1,41) if p not in p_uk+p_cal]

		tl = [3,7]	#Image Indexes used as Test (not included in the database)	
		cl = [5]	#Image Indexes used to choose the threshold (not included in the database)
		ni = 10		#Number of Images per person

		folder = "%s/att_faces" % (config.DATASET_PATH,)
		self.X,self.Y,self.metadb,self.rtcl = misc.create_image_database_3(folder,ni,p_db,p_uk,tl,skip=cl)
		_,self.C,_,self.calibration = misc.create_image_database_3(folder,ni,p_db,p_cal,cl,skip=tl)

		return self

	def run(self):
		space = mathlib.Eigenfaces(self.X,self.N_EIGENFACES)
		Px = space.project(self.X)

		for images,cases in ((self.C,self.calibration),(self.Y,self.rtcl)):
			projected = space.project(images)
			for i,case in enumerate(cases):
				case["vector"] = projected[:,i]
			self.match_rtcl(self.metadb,cases,Px)

		self.threshold = mathlib.choose_threshold(
			[(r["distance"],r["person_owner"]==r["person_identified"]) for r in self.calibration if not r["unknown"]],
			[r["distance"] for r in self.calibration if r["unknown"]] )

		self.print_results(self.rtcl,self.threshold)
		imglib.draw_results(self.rtcl)	
		return self

	def print_results(self,rtcl,threshold):
		correct = {False:0,True:0}		#The key tells if the person is unknown
		total = {False:0,True:0}
		distances = {"Correct":[],"Incorrect":[],"Unknown":[]}

		print("Match Results (threshold %.2f)\n" % (threshold,))
		for r in rtcl:
			refused = r["distance"]>threshold
			right_person = r["person_owner"]==r["person_identified"]
			right = refused if r["unknown"] else (right_person and not refused)

			total[r["unknown"]]+=1
			if right:
				correct[r["unknown"]]+=1
			distances["Unknown" if r["unknown"] else ("Correct" if right_person else "Incorrect")].append(r["distance"])

			print("Person %d identified as %d (%s) with distance %.2f \t %s" % (r["person_owner"],r["person_identified"],r["match_image"],r["distance"],"unknown" if refused else ("correctly" if right else "incorrectly")))

		self.right_db = 1.0*correct[False]/total[False]
		self.right_uk = 1.0*correct[True]/total[True]
		self.right = 1.0*(correct[False]+correct[True])/len(rtcl)

		print("**Database People**\n# Test Images: %d \n%% Right %.2f \n" % (total[False],self.right_db))
		print("**Unknown People**\n# Test Images: %d \n%% Right %.2f \n" % (total[True],self.right_uk))
		print("**General Results**\n# Test Images: %d \n%% Right %.2f \n" % (len(rtcl),self.right))

		for name in ("Correct","Incorrect","Unknown"):
			d = distances[name]
			if d:
				print("%s Distance: lowest %.2f average %.2f highest %.2f" % (name,min(d),sum(d)/len(d),max(d)))

		return self

class ExperimentFriends(Experiment):
	"""
		The database will be formed by 6 pictures of each Friend's character TV show. The database structure
		it is the same of the AT&T database.

	"""
	def setup(self):
		self.tl = [6]		#Image Indexes from each person used as Test (not included in the database)
		self.ni = 6		#Number of Images per person 
		self.X,self.Y = misc.create_image_database_2( "%s/friends_database/crop" % (config.DATASET_PATH,),6,self.ni,self.tl)
		return self

	def run(self):
		Px,Py = mathlib.run_PCA(self.X,self.Y)
		self.match_images("friends_database",self.ni-len(self.tl),Px,Py,1)
		return self	

if __name__=="__main__":
	#From the experiments folder: python3 -m eigenfaces.experiments
	Experiment3().setup().run()
