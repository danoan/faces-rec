#coding:utf-8
import collections
import os
import subprocess
import sys
import threading

from .store import ENDED,Conflict,now

class Runner():
	'''
		Runs the trainings, one after the other, each one in a process of its own (worker.py). While that process runs, only
		it writes training.json. To stop it, a file called cancel is put in its folder.
	'''
	def __init__(self,store,threads=0):
		self._store = store
		self._threads = threads
		self._queue = collections.deque()
		self._running = None
		self._closing = False
		self._changed = threading.Condition()

		for t in store.trainings():
			if t["state"] not in ENDED:
				store.update(t["id"],state="interrupted",ended=now(),error="The service stopped before the training ended")

		self._thread = threading.Thread(target=self._run,daemon=True)
		self._thread.start()

	def submit(self,dataset,options):
		with self._changed:
			training = self._store.new_training(dataset,options)
			self._queue.append(training["id"])
			self._changed.notify_all()
		return training

	def cancel(self,id):
		with self._changed:
			training = self._store.training(id)
			if id in self._queue:
				self._queue.remove(id)
				return self._store.update(id,state="cancelled",ended=now())
			if training["state"] in ENDED or id!=self._running:
				raise Conflict("The training has already ended")
			self._ask_to_stop(id)
			return training

	def _ask_to_stop(self,id):
		with open(os.path.join(self._store.model_folder(id),"cancel"),"w"):
			pass

	def close(self):
		'''Stops the training that is running. The stages it has done are kept'''
		with self._changed:
			self._closing = True
			for id in self._queue:
				self._store.update(id,state="interrupted",ended=now(),error="The service stopped before the training started")
			self._queue.clear()
			if self._running is not None:
				self._ask_to_stop(self._running)
			self._changed.notify_all()
		self._thread.join()

	def _run(self):
		while True:
			with self._changed:
				while not self._queue and not self._closing:
					self._changed.wait()
				if self._closing:
					return
				id = self._running = self._queue.popleft()
				self._store.update(id,state="running",started=now())
			try:
				self._train(id)
			finally:
				with self._changed:
					self._running = None

	def _wait(self,process):
		waited = 0
		while True:
			try:
				return process.wait(1)
			except subprocess.TimeoutExpired:
				#It stops by itself soon after it is asked to. If it does not, it is stuck
				waited += 1 if self._closing else 0
				if waited>=30:
					process.kill()

	def _train(self,id):
		folder = self._store.model_folder(id)
		log = os.path.join(folder,"log.txt")
		error = None
		try:
			with open(log,"wb") as out:
				#In a session of its own, so that a Ctrl+C in the terminal only reaches the service, which stops it in order
				process = subprocess.Popen([sys.executable,"-m","faces_server.worker",folder,str(self._threads),str(os.getpid())],stdin=subprocess.DEVNULL,stdout=out,stderr=out,start_new_session=True)
				code = self._wait(process)
			if code!=0:
				error = "The process of the training ended with code %d. See %s" % (code,log)
		except OSError as e:
			error = "The training could not start: %s" % (e,)

		training = self._store.training(id)
		if training["state"] not in ENDED:
			self._store.update(id,state="failed",ended=now(),error=error or "The process of the training ended without a result")
		elif self._closing and training["state"]=="cancelled":
			self._store.update(id,state="interrupted",error="The service stopped before the training ended")
