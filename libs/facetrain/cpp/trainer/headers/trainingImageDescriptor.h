#ifndef __TRAINING_IMAGE_DESCRIPTOR__
#define __TRAINING_IMAGE_DESCRIPTOR__

#include <cstdlib>
#include <list>
#include "imageSource.h"
#include "classifier/headers/classifier.h"

class TID{
public:
    /*An image to be cropped, after being made scale times smaller*/
    TID(ImageSource* source, ImageSource::Group group, int index, Point original_size, double scale, Point crop_size);

    IntegralImage* _ii;     //Of the image already made smaller. NULL until the first crop is asked for

    ImageSource* _source;
    ImageSource::Group _group;
    int _index;
    double _scale;

    int _last_crop;
    int _crops_read;
    int _max_crops;
    int _random_hop;
    int _shift_step;
    Point _crop_size;

    static int prime_numbers[146]; 

    std::list<ulong**> _crops;
    void freeCrops();

    /*Frees the image and the crops. TIDs are copied around, so there is no destructor to do it*/
    void release();

    /*
    Goes on until it finds n crops that cc takes for faces (any crop, if cc is NULL) or until there are no
    more. They are left in _crops, as integral images. totalRead: how many crops were looked at.
    */
    int loadNextCrops(int n, int& totalRead, int& theEnd, const ClassifierInterface* cc);
    int choose_random_hop(int total_crops);

};

#endif
