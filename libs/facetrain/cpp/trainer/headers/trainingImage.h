#ifndef __TRAINING_IMAGE__
#define __TRAINING_IMAGE__

#include "classifier/headers/integralImage.h"
#include "features/headers/libfeatures.h"

#define SCENE 0
#define FACE 1

class TrainingImage{
private:
    TrainingImage(const TrainingImage&);            //Not copyable: it owns _ii
    TrainingImage& operator=(const TrainingImage&);
public:
    ulong _tt;              //FACE or SCENE
    IntegralImage* _ii;

    /*pixels: grey levels from 0 to 255, row by row*/
    TrainingImage(const unsigned char* pixels, int width, int height, ulong tt):_tt(tt),_ii(new IntegralImage(pixels,width,height)){};

    /*data is already an integral image. It is copied*/
    TrainingImage(ulong** data, Point size, ulong tt):_tt(tt),_ii(new IntegralImage(data,size)){};
    ~TrainingImage(){delete _ii;};

    double filter(const FeatureMask& fm) const{return _ii->filter(fm);};
};

#endif
