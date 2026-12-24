#coding:utf-8
import asyncio
import contextlib
import json
from typing import Annotated,Dict,List,Literal,Optional
from urllib.parse import urlsplit

import facedetect
import facetrain
import numpy as np
from facetrain.dataset import read_grey
from fastapi import FastAPI,File,Form,HTTPException,Query,Request,UploadFile
from fastapi.responses import FileResponse,JSONResponse,StreamingResponse
from pydantic import BaseModel,ConfigDict,Field
from starlette.middleware.trustedhost import TrustedHostMiddleware

from .runner import Runner
from .store import DEFAULT_MODEL,ENDED,Conflict,NotFound

MAX_DATASET_BYTES = 2*1000*1000*1000
MAX_PHOTO_BYTES = 30*1000*1000
MAX_BODY_BYTES = 100*1000

#Seconds between two looks at a training, for those who follow it
FOLLOW = 0.3

DEFAULTS = facetrain.Options()


class Options(BaseModel):
	model_config = ConfigDict(extra="forbid")

	stages: int = Field(DEFAULTS.stages,ge=1,le=100,description="At most this number of stages")
	stage_features: int = Field(DEFAULTS.stage_features,ge=1,le=5000,description="At most this number of features in each stage")
	false_positives: float = Field(DEFAULTS.false_positives,ge=0,le=1,description="It ends when at most this share of the scenes passes the whole cascade")
	detection: float = Field(DEFAULTS.detection,gt=0,le=1,description="Share of the faces that the whole cascade has to keep")
	stage_false_positives: float = Field(DEFAULTS.stage_false_positives,gt=0,le=1,description="A stage is done when at most this share of the scenes passes it")
	stage_detection: float = Field(DEFAULTS.stage_detection,gt=0,le=1,description="Share of the faces that each stage has to keep")
	step: int = Field(DEFAULTS.step,ge=1,le=100,description="Pixels between a feature and the next. Smaller is slower and better")
	smallest_feature: int = Field(DEFAULTS.smallest_feature,ge=2,le=1000,description="Side of the smallest feature, in pixels")
	faces: int = Field(DEFAULTS.faces,ge=1,le=50000,description="At most this number of faces to train with")
	validation_faces: int = Field(DEFAULTS.validation_faces,ge=1,le=50000)
	scenes: int = Field(DEFAULTS.scenes,ge=1,le=50000,description="How many crops of the scenes each stage is trained with")
	validation_scenes: int = Field(DEFAULTS.validation_scenes,ge=1,le=50000)
	seed: int = Field(DEFAULTS.seed,ge=0,le=2**31-1,description="The same seed, images and options give the same detector")

class TrainingRequest(BaseModel):
	model_config = ConfigDict(extra="forbid",json_schema_extra={"example":{"dataset":"mine","options":{"stages":5,"stage_features":50,"step":3,"smallest_feature":6,
		"faces":1000,"validation_faces":500,"scenes":1000,"validation_scenes":1000}}})

	dataset: str = Field(description="Name of the dataset. See /datasets")
	options: Options = Options()

class Stage(BaseModel):
	number: int
	features: int
	total_features: int = Field(description="Of the cascade up to this stage")
	images: int = Field(description="How many images it was trained with")
	false_positives: float = Field(description="Share of the validation scenes taken for faces by the cascade up to this stage")
	detection: float = Field(description="Share of the validation faces that it recognises")
	seconds: float

class Training(BaseModel):
	id: str = Field(description="Also the id of the model it makes")
	state: Literal["queued","running","done","cancelled","failed","interrupted"]
	dataset: str
	options: Options
	created: str
	started: Optional[str]
	ended: Optional[str]
	reason: Optional[str] = Field(description="Why it ended: reached (the false positives that were asked for), stages (the maximum number of them), "
		"no_improvement, no_images (no scene is left that fools the detector) or cancelled")
	error: Optional[str]
	stages: List[Stage]
	progress: Optional[dict] = Field(description="What it is doing in the current stage")

class Dataset(BaseModel):
	name: str
	face_size: int
	images: Dict[str,int]

class Skipped(BaseModel):
	file: str
	reason: str

class NewDataset(Dataset):
	skipped: List[Skipped] = Field(description="Images that could not be used")

class Model(BaseModel):
	id: str
	training: Optional[Training] = Field(description="How it was made. Empty for the default one, that comes with the library")

class Box(BaseModel):
	x: int
	y: int
	w: int
	h: int
	score: float
	windows: int = Field(description="In how many windows around there a face was found. Real faces usually have many")

class Detection(BaseModel):
	width: int
	height: int
	faces: List[Box]


class Guard():
	'''Refuses requests that are too large, and those that a page of another site makes behind the back of the user'''
	def __init__(self,app):
		self.app = app

	async def __call__(self,scope,receive,send):
		if scope["type"]=="http" and scope["method"] not in ("GET","HEAD"):
			headers = dict(scope["headers"])
			origin = headers.get(b"origin")
			if origin is not None and urlsplit(origin.decode("latin-1")).netloc!=headers.get(b"host",b"").decode("latin-1"):
				return await JSONResponse({"detail":"Requests from other sites are not accepted"},403)(scope,receive,send)

			path = scope["path"].rstrip("/")
			limit = MAX_DATASET_BYTES if path=="/datasets" else (MAX_PHOTO_BYTES if path.endswith("/detect") else MAX_BODY_BYTES)
			size = headers.get(b"content-length",b"")
			if b"transfer-encoding" in headers and not size:
				return await JSONResponse({"detail":"The size of the content has to be told, in Content-Length"},411)(scope,receive,send)
			if size and (not size.isdigit() or int(size)>limit):
				return await JSONResponse({"detail":"The limit is %d MB" % (max(1,limit//10**6),)},413)(scope,receive,send)
		await self.app(scope,receive,send)


def create_app(store,threads=0):
	@contextlib.asynccontextmanager
	async def lifespan(app):
		app.state.closing = False
		app.state.runner = Runner(store,threads)
		yield
		app.state.closing = True
		await asyncio.to_thread(app.state.runner.close)

	app = FastAPI(title="faces-rec",version="1.0",lifespan=lifespan,description="Trains face detectors (Viola-Jones) and uses them.\n\n"
		"1. Send your images to `POST /datasets`.\n2. Start a training with `POST /trainings`, and follow it in `GET /trainings/{id}`.\n"
		"3. Use the detector in `POST /models/{id}/detect`. The model has the same id as the training.\n\n"
		"There is always a model called `default`, that comes with the library.")
	app.add_middleware(Guard)
	app.add_middleware(TrustedHostMiddleware,allowed_hosts=["127.0.0.1","localhost"])

	@app.exception_handler(NotFound)
	async def not_found(request,e):
		return JSONResponse({"detail":str(e)},404)

	@app.exception_handler(Conflict)
	async def conflict(request,e):
		return JSONResponse({"detail":str(e)},409)

	@app.exception_handler(facetrain.DatasetError)
	async def bad_dataset(request,e):
		return JSONResponse({"detail":str(e)},422)

	missing = {404:{"description":"It does not exist"}}
	conflicting = {409:{"description":"It is not possible in its current state"}}

	@app.get("/datasets",tags=["datasets"],summary="List the datasets")
	def datasets() -> List[Dataset]:
		return store.datasets()

	@app.post("/datasets",status_code=201,tags=["datasets"],summary="Send images",responses=conflicting)
	def add_dataset(
		name: Annotated[str,Form(pattern=r"^[A-Za-z0-9][A-Za-z0-9_-]{0,63}$",description="Letters, digits, - and _")],
		images: Annotated[UploadFile,File(description="A zip")],
		validation: Annotated[float,Form(gt=0,lt=1,description="Share of the people, and of the scenes, to validate with")] = 0.2,
		mirror: Annotated[bool,Form(description="Also train with the faces mirrored")] = True
	) -> NewDataset:
		'''
		The zip needs two folders:

		- `faces`: photos already framed on one face. Put the photos of the same person in a subfolder, so that they are
		  never used both to train and to validate.
		- `scenes`: photos **without any face**. One with a face spoils the training.

		The faces are made square and resized to 24x24 pixels. Thousands of each are needed for a good detector, but a
		few hundred are enough to try.
		'''
		return store.add_dataset(name,images.file,validation,mirror)

	@app.get("/trainings",tags=["trainings"],summary="List the trainings, the newest first")
	def trainings() -> List[Training]:
		return store.trainings()

	@app.post("/trainings",status_code=202,tags=["trainings"],summary="Start a training",responses={**missing,**conflicting})
	def start(training: TrainingRequest,request: Request) -> Training:
		'''
		It answers right away, and the training goes on in the background. Only one runs at a time: the others wait.
		With the options of the example it takes less than a minute, and with the default ones it can take an hour.
		'''
		return request.app.state.runner.submit(training.dataset,training.options.model_dump())

	@app.get("/trainings/{id}",tags=["trainings"],summary="See how a training is going",responses=missing)
	def training(id: str) -> Training:
		return store.training(id)

	@app.get("/trainings/{id}/events",tags=["trainings"],summary="Follow a training",response_class=StreamingResponse,
		responses={**missing,200:{"description":"Server-sent events","content":{"text/event-stream":{"schema":{"type":"string"}}}}})
	async def events(id: str,request: Request):
		'''
		Server-sent events, until the training ends: `stage` for each stage that is done, `progress` for what it is doing
		now, and `end` with the whole training. Stages that were already done are sent first.
		'''
		await asyncio.to_thread(store.training,id)
		def event(name,content):
			return "event: %s\ndata: %s\n\n" % (name,json.dumps(content))

		async def follow():
			sent,progress = 0,None
			while not request.app.state.closing:
				t = await asyncio.to_thread(store.training,id)
				for s in t["stages"][sent:]:
					yield event("stage",s)
				sent = len(t["stages"])
				if t["state"] in ENDED:
					yield event("end",Training(**t).model_dump())
					return
				if t["progress"] is not None and t["progress"]!=progress:
					progress = t["progress"]
					yield event("progress",progress)
				await asyncio.sleep(FOLLOW)
		return StreamingResponse(follow(),media_type="text/event-stream",headers={"Cache-Control":"no-cache"})

	@app.post("/trainings/{id}/cancel",status_code=202,tags=["trainings"],summary="Stop a training",responses={**missing,**conflicting})
	def cancel(id: str,request: Request) -> Training:
		'''The stages already done are kept, and make a detector. It can take some seconds to stop.'''
		return request.app.state.runner.cancel(id)

	def has_cascade(id):
		try:
			store.cascade(id)
			return True
		except (Conflict,NotFound):
			return False

	@app.get("/models",tags=["models"],summary="List the detectors that can be used")
	def models() -> List[Model]:
		return [{"id":t["id"],"training":t} for t in store.trainings() if has_cascade(t["id"])] + [{"id":DEFAULT_MODEL,"training":None}]

	@app.get("/models/{id}/file",tags=["models"],summary="Download a detector",response_class=FileResponse,responses={**missing,**conflicting})
	def model_file(id: str):
		'''The cascade file, for `facedetect.Detector(file)`.'''
		return FileResponse(store.cascade(id),media_type="text/plain",filename="cascade_"+id)

	@app.post("/models/{id}/detect",tags=["models"],summary="Find the faces of a photo",responses={**missing,**conflicting})
	def detect(id: str,
		photo: Annotated[UploadFile,File()],
		min_face: Annotated[Optional[int],Query(ge=1,description="Side of the smallest face, in pixels. By default, 5% of the shorter side of the photo")] = None,
		min_windows: Annotated[int,Query(ge=1,description="Ignore the faces that were found in fewer windows")] = 3
	) -> Detection:
		path = store.cascade(id)
		try:
			grey = np.array(read_grey(photo.file))
		except facetrain.DatasetError as e:
			raise HTTPException(422,"The photo cannot be used: %s" % (e,)) from e
		height,width = grey.shape
		if min_face is None:
			min_face = int(min(grey.shape)*0.05)
		found = facedetect.Detector(path).detect(grey,min(min_face,max(grey.shape)+1))
		return {"width":width,"height":height,"faces":[b._asdict() for b in found if b.windows>=min_windows]}

	return app
