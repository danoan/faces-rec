#ifndef __IMAGE_SOURCE__
#define __IMAGE_SOURCE__

#include <string>
#include <vector>

#include "base/headers/basic.h"

struct GreyImage{
    int width,height;
    std::vector<unsigned char> pixels;      //Row by row

    GreyImage(int width=0, int height=0):width(width),height(height),pixels((size_t) width*height){};
};

/*Shrinks the image by averaging boxes of about factor x factor pixels*/
GreyImage shrink(const GreyImage& image, double factor);

/*Where the images of a training come from. The training does not read files*/
class ImageSource{
public:
    enum Group{ TRAINING_FACES, VALIDATION_FACES, TRAINING_SCENES, VALIDATION_SCENES };

    virtual ~ImageSource(){};
    virtual int count(Group group) = 0;
    virtual Point size(Group group, int index) = 0;

    /*Throws std::runtime_error if the image cannot be read*/
    virtual GreyImage load(Group group, int index) = 0;

    /*For the messages*/
    virtual std::string name(Group group, int index);
};

#endif
