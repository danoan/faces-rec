#include "../headers/detection.h"
#include "../headers/config.h"
#include "../headers/image.h"

std::unique_ptr<IntegralImage> loadIntegralImage(const std::string& path){
	ulong** data;
	Point size;
	loadImage(&data,path.c_str(),&size);
	std::unique_ptr<IntegralImage> ii( new IntegralImage(data,size) );
	freeImgData(data,size);
	return ii;
}

Detector configuredDetector(Point ardis){
	double min_face = Config::DETECTOR_MIN_FACE;
	if(Config::DETECTOR_SCAN_WINDOW_FACTOR!=0.0) min_face = Config::DETECTOR_SCAN_WINDOW_FACTOR*std::min(ardis.x,ardis.y);

	return Detector(ardis,min_face,Config::DETECTOR_GENERATIONS,Config::DETECTOR_SHIFT_STEP,Config::DETECTOR_OVERLAP);
}

void drawDetections(const std::string& img_path, const std::vector<Detection>& detections, const std::string& save_path, bool display){
	std::vector<int> corners;
	for(size_t i=0;i<detections.size();i++){
		const Detection& d = detections[i];
		int c[4] = {d.x,d.y,d.x+d.w-1,d.y+d.h-1};
		corners.insert(corners.end(),c,c+4);
	}

	std::vector<int*> boxes;
	for(size_t i=0;i<detections.size();i++) boxes.push_back(&corners[4*i]);

	drawRectangles(img_path.c_str(),boxes.size(),boxes.data(),"white",save_path.empty()?0:1,save_path.c_str(),display);
}
