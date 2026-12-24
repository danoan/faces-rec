#ifndef __DRAWINGS__
#define __DRAWINGS__

#include <stdint.h>

#include "trainer/headers/imageSource.h"

/*
Drawn faces, and drawn things that are not faces, so that the lesson can train a detector without photos of anybody.
Everything comes from the seed of Random, and is the same in every computer (rand() is not).
*/
class Random{
private:
    uint64_t _state;
public:
    explicit Random(uint64_t seed):_state(seed*0x9E3779B97F4A7C15ull+0x1234567){};

    uint64_t next();
    double between(double a, double b);
    int below(int n);       //From 0 to n-1
};

/*A square with a face, framed like the ones the detector is trained with*/
GreyImage drawFace(Random& rnd, int side);

/*
A square without a face. Some are only stripes or boxes, and some have something of a face: an animal, a clock, a car seen
from the front, a face that is upside down
*/
GreyImage drawOther(Random& rnd, int side);

/*A picture with things on it, and with faces: side of each one and where it is, in boxes (x,y,side for each face)*/
GreyImage drawPicture(Random& rnd, int width, int height, int faces, std::vector<int>& boxes);

#endif
