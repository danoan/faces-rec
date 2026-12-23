#ifndef __DETECTOR__
#define __DETECTOR__

#include <string>
#include <vector>

#include "../../util/headers/basic.h"
#include "../../util/headers/image.h"
#include "../../classifier/headers/libclassifier.h"

#include "subwindowGenerator.h"

struct Detection{
	int x,y,w,h;
	double score;
	int merged;		//How many windows were accepted around this one, itself included
};

/*Area of the intersection over the area of the union*/
double overlap(const Detection& a, const Detection& b);

/*Keeps the best detection of each group of detections that overlap more than max_overlap*/
std::vector<Detection> suppressOverlaps(std::vector<Detection> detections, double max_overlap);

class Detector{
private:
	int _ng;
	Point _wr;			//Window size of the training set
	int _shift_step;
	int _min_face;
	double _max_overlap;

public:
	/*See SubwindowGenerator for ng, shift_step and min_face*/
	Detector(int ng, Point wr, int shift_step, int min_face, double max_overlap);

	/*Every window that the classifier accepts. With ac<0, it uses its own acceptance coefficients*/
	std::vector<Detection> acceptedWindows(const ClassifierInterface& ci, const IntegralImage& ii, double ac=-1.0) const;

	/*The faces of the image, best score first*/
	std::vector<Detection> detect(const ClassifierInterface& ci, const IntegralImage& ii, double ac=-1.0) const;
};

/*Draws the detections over the image. It is only saved if save_path is not empty*/
void drawDetections(const std::string& img_path, const std::vector<Detection>& detections, const std::string& save_path, bool display);

#endif
