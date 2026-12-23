#ifndef __SUBWINDOW_GENERATOR__
#define __SUBWINDOW_GENERATOR__

#include <vector>

#include "base/headers/basic.h"

/*Which windows of an image are looked at*/
class SubwindowGenerator{
public:
	Point _img_size;
	Point _wr;			//Size of the images the classifier was trained with

	int _shift_step;	//In pixels of a window of size _wr. It grows with the window
	double _ce0;		//Scale of the smallest window
	double _ce_max;		//Scale of the largest window that fits in the image

	/*min_face: width and height, in pixels, of the smallest window. It cannot be smaller than wr*/
	SubwindowGenerator(Point img_size, Point wr, int shift_step, double min_face);

	/*Scales of ng different window sizes, from the smallest to the largest. If ng is 0, of every size*/
	std::vector<double> scales(int ng) const;

	/*Pixels between two neighbour windows of that scale*/
	int step(double ce) const;
};

double fixed_factor(int ng, double ce0, double cef);

#endif
