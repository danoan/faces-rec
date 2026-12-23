#ifndef __TRAINING_IMAGE_DESCRIPTOR__
#define __TRAINING_IMAGE_DESCRIPTOR__

#include <string>
#include <cstdlib>
#include <list>
#include "../../util/headers/image.h"

class TID{
public:
    /*An image to be used whole*/
    TID(std::string img_path);

    /*An image to be cropped, after being made scale times smaller*/
    TID(std::string img_path, Point original_size, double scale);

    ulong** _img_data;
    Point _img_size;

    std::string _img_path;
    double _scale;

    bool _crop_selector;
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

    int loadNextCrops(int n, int& totalRead, int& theEnd, int(* checkData)(ulong**,Point,void*), void* vp);
    int choose_random_hop(int total_crops);

};

#endif
