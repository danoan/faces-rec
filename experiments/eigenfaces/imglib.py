#coding:utf-8

import os

from PIL import Image,ImageDraw,ImageFont


#Converts the image data to a row vector
def img_to_rvector(img):
	return list(img.convert('L').tobytes())

def read_rvector(path):
	with Image.open(path) as img:
		return img_to_rvector(img)

#Given a folder, turn all the images on grayscale mode
def normalize_images(folder,n):
	for k in range(1,n+1):
		path = "%s/img_%d.jpg" % (folder,k)
		with Image.open(path) as img:
			grey = img.convert('L')
		grey.save(path)

'''Given a folder, the files are renamed to a number, keeping their extension'''
def normalize_scene_images(folder):
	#In two steps, because a file may already have the name that another one is going to receive
	renamed = []
	for count,fn in enumerate(sorted(os.listdir(folder))):
		extension = fn.split(".")[-1]
		temporary = "%s/.renaming_%d.%s" % (folder,count,extension)
		os.rename("%s/%s" % (folder,fn),temporary)
		renamed.append( (temporary,"%s/%d.%s" % (folder,count,extension)) )

	for temporary,path in renamed:
		os.rename(temporary,path)


'''
	As input, receives the experiments results, and draws test_image |
	recognized_image | distance and saves it as a PNG file
'''
def draw_results(rtcl,path="saida.png"):
	with Image.open(rtcl[0]["test_image"]) as img:
		im_w,im_h = img.size
	txt_w = 135
	col_gap = 20
	row_gap = 50

	width = (2*im_w+4*col_gap+txt_w)
	height = len(rtcl)*(im_h+row_gap)+row_gap

	new_im = Image.new('RGB',(width,height),(255,255,255))
	draw = ImageDraw.Draw(new_im)

	try:
		font = ImageFont.truetype("/usr/share/fonts/truetype/freefont/FreeSans.ttf",22)
	except OSError:
		font = ImageFont.load_default()

	cur_h = row_gap
	for r in rtcl:
		cur_w = col_gap
		for name in (r["test_image"],r["match_image"]):
			with Image.open(name) as img:
				new_im.paste(img,(cur_w,cur_h))
			cur_w+=im_w+col_gap

		draw.text((cur_w,cur_h+im_h//2),"%.2f" % ( r["distance"],),(0,0,0),font=font)
		cur_h+=im_h+row_gap

	new_im.save(path)
