#include "../headers/detector.h"

#include <algorithm>
#include <memory>

static double commonArea(const Detection& a, const Detection& b){
	double w = std::min(a.x+a.w,b.x+b.w) - std::max(a.x,b.x);
	double h = std::min(a.y+a.h,b.y+b.h) - std::max(a.y,b.y);
	return w<=0 || h<=0 ? 0 : w*h;
}

static const double MAX_INSIDE = 0.5;

/*Counting only the windows, a nose would sometimes win over its face. Chosen on the validation photos of LFW*/
static bool betterSupport(const Detection& a, const Detection& b){
	double sa=1.0*a.merged*a.w, sb=1.0*b.merged*b.w;
	return sa!=sb ? sa>sb : a.score>b.score;
}

static bool betterScore(const Detection& a, const Detection& b){
	return a.score>b.score;
}

double overlap(const Detection& a, const Detection& b){
	double common = commonArea(a,b);
	return common/(1.0*a.w*a.h + 1.0*b.w*b.h - common);
}

std::vector<Detection> suppressOverlaps(std::vector<Detection> detections, double max_overlap){
	std::stable_sort(detections.begin(),detections.end(),betterScore);

	std::vector<Detection> kept;
	for(size_t i=0;i<detections.size();i++){
		size_t k=0;
		while(k<kept.size() && overlap(kept[k],detections[i])<=max_overlap) k++;

		if(k<kept.size()) kept[k].merged += detections[i].merged;
		else kept.push_back(detections[i]);
	}
	return kept;
}

std::vector<Detection> suppressNested(std::vector<Detection> detections){
	std::stable_sort(detections.begin(),detections.end(),betterSupport);

	std::vector<Detection> kept;
	for(size_t i=0;i<detections.size();i++){
		const Detection& d = detections[i];
		size_t k=0;
		while(k<kept.size() && commonArea(kept[k],d)<=MAX_INSIDE*std::min(1.0*d.w*d.h,1.0*kept[k].w*kept[k].h)) k++;
		if(k==kept.size()) kept.push_back(d);
	}

	std::stable_sort(kept.begin(),kept.end(),betterScore);
	return kept;
}

Detector::Detector(Point wr, double min_face, int ng, int shift_step, double max_overlap):
	_ng(ng),_wr(wr),_shift_step(shift_step),_min_face(min_face),_max_overlap(max_overlap){}

std::vector<Detection> Detector::acceptedWindows(const ClassifierInterface& ci, const IntegralImage& ii, double ac) const{
	SubwindowGenerator generator(ii._size,_wr,_shift_step,_min_face);
	std::vector<double> scales = generator.scales(_ng);
	std::vector<Detection> accepted;

	for(size_t i=0;i<scales.size();i++){
		std::unique_ptr<ClassifierInterface> resized(ci.clone());	//The classifier of the caller is not touched
		resized->resize(scales[i]);

		Subwindow sw(0,0,_wr,scales[i],i);
		int step = generator.step(scales[i]);
		for(sw._y=0; sw._y+sw._size.y<=ii._size.y; sw._y+=step){
			for(sw._x=0; sw._x+sw._size.x<=ii._size.x; sw._x+=step){
				double score;
				if( resized->evaluate(ii,sw,ac,&score) ){
					Detection d = {sw._x, sw._y, (int) sw._size.x, (int) sw._size.y, score, 1};
					accepted.push_back(d);
				}
			}
		}
	}
	return accepted;
}

std::vector<Detection> Detector::detect(const ClassifierInterface& ci, const IntegralImage& ii, double ac) const{
	return suppressNested( suppressOverlaps(acceptedWindows(ci,ii,ac),_max_overlap) );
}
