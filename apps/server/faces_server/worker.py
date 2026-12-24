#coding:utf-8
'''The process of one training: python -m faces_server.worker FOLDER THREADS SERVICE. Started by runner.py. SERVICE is the number of its process'''
import os
import sys
import time

import facetrain

from .store import now,read_json,write_json

#Between two looks at the cancel file, and between two writes of the progress
SECONDS = 0.3

def main(folder,threads,service):
	path = os.path.join(folder,"training.json")
	training = read_json(path)
	state = {"asked":0,"stop":False,"wrote":0}

	def save(**changes):
		training.update(changes)
		write_json(path,training)

	def cancelled():
		if not state["stop"] and time.monotonic()-state["asked"]>=SECONDS:
			state["asked"] = time.monotonic()
			#If the service was killed, nobody would be waiting for the result
			state["stop"] = os.path.exists(os.path.join(folder,"cancel")) or os.getppid()!=service
		return state["stop"]

	def on_stage(model):
		model.save(os.path.join(folder,"cascade"))
		save(stages=[s._asdict() for s in model.stages],progress=None)

	def on_feature(stage,features,false_positives,detection):
		if time.monotonic()-state["wrote"]>=SECONDS:
			state["wrote"] = time.monotonic()
			save(progress={"doing":"adding features","stage":stage,"features":features,"false_positives":false_positives,"detection":detection})

	def on_search(kind,have,wanted):
		save(progress={"doing":"looking for %s scenes that fool the detector" % (kind,),"stage":len(training["stages"]),"have":have,"wanted":wanted})

	try:
		model = facetrain.train(training["dataset_folder"],on_stage=on_stage,on_feature=on_feature,on_search=on_search,cancelled=cancelled,
			threads=threads,**training["options"])
	except (facetrain.DatasetError,facetrain.TrainingError) as e:
		save(state="failed",error=str(e),ended=now(),progress=None)
		return
	save(state="cancelled" if model.reason=="cancelled" else "done",reason=model.reason,ended=now(),progress=None)

if __name__=="__main__":
	main(sys.argv[1],int(sys.argv[2]),int(sys.argv[3]))
