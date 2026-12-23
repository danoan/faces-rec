#include "facedetect.h"

#include <cstdio>
#include <cstdlib>
#include <new>
#include <stdexcept>

#include "classifier/headers/libclassifier.h"
#include "detector/headers/libdetector.h"

struct fd_detector{
	CascadeClassifier cascade;
};

//Exceptions cannot leave a C function
static void explain(const char* what, char* error, int error_size){
	if(error!=NULL && error_size>0) snprintf(error,error_size,"%s",what);
}

fd_detector* fd_load(const char* cascade_path, char* error, int error_size){
	fd_detector* detector = NULL;
	try{
		if(cascade_path==NULL) throw std::invalid_argument("No cascade was given");
		detector = new fd_detector;
		detector->cascade.load(cascade_path);
		return detector;
	}catch(const std::exception& e){
		explain(e.what(),error,error_size);
	}
	delete detector;
	return NULL;
}

void fd_free(fd_detector* detector){
	delete detector;
}

int fd_smallest_face(const fd_detector* detector){
	Point p = detector->cascade._classifiers[0]._ardis;
	return p.x>p.y ? p.x : p.y;
}

int fd_detect(const fd_detector* detector, const unsigned char* grey, int width, int height, int min_face, fd_box** boxes, char* error, int error_size){
	try{
		if(detector==NULL || grey==NULL || boxes==NULL) throw std::invalid_argument("The detector, the pixels and boxes are needed");
		*boxes = NULL;
		if(width<=0 || height<=0) throw std::invalid_argument("The image is empty");

		const CascadeClassifier& cascade = detector->cascade;
		std::vector<Detection> found = Detector(cascade._classifiers[0]._ardis,min_face).detect(cascade,IntegralImage(grey,width,height));
		if(found.empty()) return 0;

		*boxes = (fd_box*) malloc(sizeof(fd_box)*found.size());
		if(*boxes==NULL) throw std::bad_alloc();
		for(size_t i=0;i<found.size();i++){
			const Detection& d = found[i];
			fd_box box = {d.x,d.y,d.w,d.h,d.score,d.merged};
			(*boxes)[i] = box;
		}
		return found.size();
	}catch(const std::exception& e){
		explain(e.what(),error,error_size);
		return -1;
	}
}

void fd_free_boxes(fd_box* boxes){
	free(boxes);
}
