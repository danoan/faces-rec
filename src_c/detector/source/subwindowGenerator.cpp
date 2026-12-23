#include "../headers/subwindowGenerator.h"

#include <algorithm>
#include <cmath>

SubwindowGenerator::SubwindowGenerator(Point img_size, Point wr, int shift_step, int min_face){
	_img_size = img_size;
	_wr = wr;
	_shift_step = shift_step;

	_ce0 = std::max( 1.0, std::max(1.0*min_face/wr.x, 1.0*min_face/wr.y) );
	if(Config::DETECTOR_SCAN_WINDOW_FACTOR!=0.0){
		_ce0 = std::max(1.0,Config::DETECTOR_SCAN_WINDOW_FACTOR);
	}

	_ce_max = std::min( 1.0*img_size.x/wr.x, 1.0*img_size.y/wr.y );
}

std::vector<Subwindow> SubwindowGenerator::generateSubwindows(int ng){
	std::vector<Subwindow> lista;
	if(_ce0>_ce_max) return lista;

	for(int cur_ng=0; ng==0 || cur_ng<ng; cur_ng++){
		double ce = fixed_factor(cur_ng,_ce0,_ce_max);		
		Point size = computeSubwindowSize(_wr,ce);
		int step = std::max(1,(int) round(_shift_step*ce));

		for(int y=0;y+size.y<=_img_size.y;y+=step){
			for(int x=0;x+size.x<=_img_size.x;x+=step){
				lista.push_back( Subwindow(x,y,_wr,ce,cur_ng) );
			}
		}

		if(ce==_ce_max) break;
	}	

	return lista;
}

double fixed_factor(int ng, double ce0, double cef){
    return std::min(cef, ce0*pow(1.25,ng));
}
