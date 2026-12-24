#coding:utf-8
'''Writes the pieces of C++ that the lesson shows, taken from the code itself: python3 extract_code.py > code.js'''
import json
import os

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)),"..","..")
DETECT = "libs/facedetect/cpp/"
TRAIN = "libs/facetrain/cpp/"

#Of each lesson: file, and how the line where the piece starts begins
PIECES = {
	"pixels":[(TRAIN+"trainer/headers/imageSource.h","struct GreyImage")],
	"patterns":[(DETECT+"classifier/source/integralImage.cpp","double IntegralImage::blocksMean"),(DETECT+"classifier/source/integralImage.cpp","double IntegralImage::filter(const FeatureMask &fm, const Point& location")],
	"sums":[(DETECT+"classifier/source/integralImage.cpp","IntegralImage::IntegralImage(const unsigned char*"),(DETECT+"classifier/source/integralImage.cpp","long IntegralImage::sum")],
	"rule":[(DETECT+"classifier/headers/classifier.h","inline int h_function"),(TRAIN+"trainer/source/classificationTable.cpp","TableItem ClassificationTable::bestCut")],
	"every":[(TRAIN+"features/source/facesFeatureFactory.cpp","FacesFeatureFactory::FacesFeatureFactory(")],
	"learning":[(TRAIN+"trainer/source/trainer.cpp","bool Trainer::keepTraining"),(TRAIN+"trainer/source/classificationTable.cpp","void ClassificationTable::updateWeights")],
	"cascade":[(DETECT+"classifier/source/classifier.cpp","double Classifier::votes"),(DETECT+"classifier/source/cascadeClassifier.cpp","bool CascadeClassifier::evaluate"),
		(DETECT+"detector/source/detector.cpp","std::vector<Detection> suppressOverlaps")],
	"detector":[(DETECT+"detector/source/detector.cpp","std::vector<Detection> Detector::acceptedWindows"),(DETECT+"detector/source/detector.cpp","std::vector<Detection> Detector::detect")]
}

def piece(path,start):
	with open(os.path.join(ROOT,path),encoding="utf-8") as f:
		lines = f.read().split("\n")
	found = [i for i,l in enumerate(lines) if l.startswith(start)]
	if len(found)!=1:
		raise SystemExit("%s has %d lines that start with: %s" % (path,len(found),start))
	first = last = found[0]
	depth = 0
	while True:
		depth += lines[last].count("{")-lines[last].count("}")
		if depth==0 and "}" in lines[last]:
			break
		last += 1
	return {"file":path,"line":first+1,"text":"\n".join(lines[first:last+1]).replace("\t","    ")}

if __name__=="__main__":
	print("//Made by apps/lesson/extract_code.py, from the C++ code. Do not edit")
	print("const CODE = "+json.dumps({lesson:[piece(*p) for p in pieces] for lesson,pieces in PIECES.items()},indent=1)+";")
