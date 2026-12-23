#include "../headers/subwindowGenerator.h"

#include <algorithm>
#include <cmath>

SubwindowGenerator::SubwindowGenerator(Point img_size, Point wr, int shift_step, double min_face){
	_img_size = img_size;
	_wr = wr;
	_shift_step = shift_step;

	_ce0 = std::max( 1.0, std::max(min_face/wr.x, min_face/wr.y) );
	_ce_max = std::min( 1.0*img_size.x/wr.x, 1.0*img_size.y/wr.y );
}

std::vector<double> SubwindowGenerator::scales(int ng) const{
	std::vector<double> list;
	if(_ce0>_ce_max) return list;

	for(int cur_ng=0; ng==0 || cur_ng<ng; cur_ng++){
		list.push_back( fixed_factor(cur_ng,_ce0,_ce_max) );
		if(list.back()==_ce_max) break;
	}
	return list;
}

int SubwindowGenerator::step(double ce) const{
	return std::max(1,(int) round(_shift_step*ce));
}

double fixed_factor(int ng, double ce0, double cef){
    return std::min(cef, ce0*pow(1.25,ng));
}
