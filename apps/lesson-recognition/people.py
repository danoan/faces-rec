#coding:utf-8
'''Drawn people, so that the lesson needs no photos of anybody. Everything comes from the seeds'''
import numpy as np
from PIL import Image,ImageDraw

NAMES = ("Alex","Kim","Sam","Robin","Noa","Charlie","Andrea","Sasha","Jules","Max","Kai","Morgan",		#The database
	"Ari","Dani","Eli","Gabi","Lou","Nico","Rene","Toni")												#Strangers
KNOWN = 12

#Of the drawing. It is made larger and then smaller, so that the lines are smooth
SIDE = 96
_BIG = 288

def _person(number):
	rnd = np.random.RandomState(1000+7*number)
	u = rnd.uniform
	return {"skin":u(135,215),"hair":u(15,120),"style":rnd.randint(4),"width":u(0.37,0.47),"brow":u(0.012,0.032),"brow_y":u(0.24,0.31),"tilt":u(-0.035,0.035),
		"eyes":u(0.155,0.215),"eye":u(0.040,0.062),"eye_y":u(0.37,0.42),"nose":u(0.12,0.20),"nose_w":u(0.035,0.075),"mouth":u(0.10,0.18),"mouth_y":u(0.73,0.79),
		"lip":u(0.012,0.030),"moustache":rnd.rand()<0.2,"beard":rnd.rand()<0.25,"glasses":rnd.rand()<0.3}

def draw(person,photo,light=None,power=None):
	'''
		Photo number photo of a person, as an array of SIDE x SIDE grey levels. In each one the face is a little out of place, and
		has other expression and light. light: from -1 (all from the left) to 1 (from the right). power: how much there is, 1 being normal. None: any
	'''
	p = _person(person)
	rnd = np.random.RandomState(50000+997*person+photo)
	u = rnd.uniform
	dx,dy,scale,smile,opened = u(-0.022,0.022),u(-0.022,0.022),u(0.96,1.04),u(-0.4,1),max(0,u(-0.05,0.035))
	side = u(-0.8,0.8) if light is None else light
	any_power = u(0.75,1.1)
	power = any_power if power is None else power

	img = Image.new("L",(_BIG,_BIG),int(u(60,150)))
	pen = ImageDraw.Draw(img)
	X = lambda x: (0.5+(x-0.5)*scale+dx)*_BIG
	Y = lambda y: (0.5+(y-0.5)*scale+dy)*_BIG
	def oval(x,y,w,h,fill,start=0,end=360):
		pen.pieslice((X(x-w),Y(y-h),X(x+w),Y(y+h)),start,end,fill=int(fill))
	def line(points,width,fill):
		pen.line([(X(x),Y(y)) for x,y in points],fill=int(fill),width=max(1,int(width*_BIG*scale)),joint="curve")

	skin,hair,w = p["skin"],p["hair"],p["width"]
	if p["style"]==1:		#Long
		pen.rectangle((X(0.5-w-0.07),Y(0.2),X(0.5+w+0.07),Y(1.1)),fill=int(hair))
	if p["style"]!=3:
		oval(0.5,0.35,w+0.06,0.46,hair)
	oval(0.5,0.50,w,0.54,skin)
	if p["style"] in (0,1):
		oval(0.5,0.06,w*0.95,0.15,hair)
	elif p["style"]==2:		#To one side
		oval(0.36,0.03,w*0.9,0.21,hair)
	if p["beard"]:
		oval(0.5,0.80,w*0.80,0.25,hair*0.6+skin*0.4,0,180)
		oval(0.5,p["mouth_y"],p["mouth"]+0.05,0.07,skin)

	for s in (-1,1):
		x = 0.5+s*p["eyes"]
		line([(x-0.085,p["brow_y"]+s*p["tilt"]),(x,p["brow_y"]-0.015),(x+0.085,p["brow_y"]-s*p["tilt"])],p["brow"],hair*0.8)
		oval(x,p["eye_y"],p["eye"]*1.55,p["eye"]*0.8,235)
		oval(x,p["eye_y"],p["eye"]*0.72,p["eye"]*0.76,35)
		if p["glasses"]:
			pen.ellipse((X(x-0.115),Y(p["eye_y"]-0.09),X(x+0.115),Y(p["eye_y"]+0.09)),outline=25,width=int(0.014*_BIG))
	if p["glasses"]:
		line([(0.5-p["eyes"]+0.115,p["eye_y"]),(0.5+p["eyes"]-0.115,p["eye_y"])],0.014,25)

	nose = p["eye_y"]+0.05+p["nose"]
	line([(0.5-p["nose_w"]*0.5,p["eye_y"]+0.04),(0.5-p["nose_w"],nose),(0.5+p["nose_w"],nose)],0.014,skin*0.62)
	my,mw = p["mouth_y"],p["mouth"]*(1+0.12*smile)
	if p["moustache"]:
		oval(0.5,my-0.045,p["mouth"]*0.95,0.032,hair*0.9)
	curve = [(0.5+mw*t,my-0.045*smile*t*t+0.02*smile) for t in np.linspace(-1,1,9)]
	if opened>0.01:
		oval(0.5,my+0.02*smile,mw*0.7,opened,45)
	line(curve,p["lip"],skin*0.45)

	grey = np.array(img.resize((SIDE,SIDE),Image.Resampling.BOX),float)
	ramp = np.linspace(-1,1,SIDE)[None,:]
	grey = grey*power*(1+0.55*side*ramp)+rnd.normal(0,3,grey.shape)
	return np.clip(np.rint(grey),0,255).astype(np.uint8)
