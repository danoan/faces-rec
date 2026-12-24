#coding:utf-8
import argparse
import os
import sys

from .store import NAME,Store

def dataset(text):
	name,_,folder = text.partition("=")
	if not NAME.match(name) or not os.path.isdir(folder):
		raise argparse.ArgumentTypeError("write it as NAME=FOLDER. The name can have letters, digits, - and _, and the folder has to exist")
	return name,os.path.abspath(folder)

def main(argv=None):
	parser = argparse.ArgumentParser(prog="faces-server",description="Trains face detectors, finds faces and tells whose they are, through HTTP. Only this computer can reach it.")
	parser.add_argument("--folder",default=".",help="where the models and the datasets that are sent are kept, in models and dataset/uploads (default: this folder)")
	parser.add_argument("--dataset",type=dataset,action="append",default=[],metavar="NAME=FOLDER",help="offer a dataset that is already in this computer. It can be repeated")
	parser.add_argument("--port",type=int,default=8000)
	parser.add_argument("--threads",type=int,default=0,help="threads of each training (default: one for each processor)")
	args = parser.parse_args(argv)

	try:
		import uvicorn
		from .app import create_app
	except ImportError as e:
		sys.exit("%s. Run: pip install '.[server]'" % (e,))

	print("Try it in http://127.0.0.1:%d/docs" % (args.port,))
	#There are no users nor passwords, so it does not listen to other computers
	uvicorn.run(create_app(Store(args.folder,dict(args.dataset)),args.threads),host="127.0.0.1",port=args.port,log_level="warning",
		timeout_graceful_shutdown=2)		#Those who follow a training would keep it open
