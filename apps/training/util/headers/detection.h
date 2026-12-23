#ifndef __DETECTION__
#define __DETECTION__

#include <memory>
#include <string>
#include <vector>

#include "classifier/headers/integralImage.h"
#include "detector/headers/detector.h"

/*Reads the image with ImageMagick, that the detection library does not use. Throws std::runtime_error*/
std::unique_ptr<IntegralImage> loadIntegralImage(const std::string& path);

/*With the options of the command line. ardis: size of the images the cascade was trained with*/
Detector configuredDetector(Point ardis);

/*Draws the detections over the image. It is only saved if save_path is not empty*/
void drawDetections(const std::string& img_path, const std::vector<Detection>& detections, const std::string& save_path, bool display);

#endif
