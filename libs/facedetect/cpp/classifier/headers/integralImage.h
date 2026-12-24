#ifndef __INTEGRAL_IMAGE__
#define __INTEGRAL_IMAGE__

#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <vector>
#include <string>

#include "base/headers/basic.h"

#include "feature/headers/libfeature.h"
#include "cudaDefs.h"



class IntegralImage{
private:
    bool _copy;
    std::vector<uint64_t> _squares;    //Integral image of the squared pixels, row by row
    double _sigma;                  //Standard deviation of the whole image

    void init(ulong**& data,Point size,bool copy);
    void computeSquares();

    IntegralImage(const IntegralImage&);            //Not copyable: it owns _data
    IntegralImage& operator=(const IntegralImage&);
public:
    ulong** _data;
    Point _size;
    
    ~IntegralImage(){
        if(_copy){
            for(int i=0;i<_size.y;i++){free(_data[i]);}
            free(_data);                    
        }
    }

    /*Of the grey levels (0 to 255) of width*height pixels, row by row*/
    IntegralImage(const unsigned char* pixels, int width, int height);

    /*Of data that is already the integral image. If copy is false, data has to exist while this object does*/
    IntegralImage(ulong**& data,Point size,bool copy);
    IntegralImage(ulong**& data,Point size);

	inline ulong** data(){return _data;};

	/*Sum of the pixels of the rectangle*/
	long sum(long x, long y, long w, long h) const;

	/*Standard deviation of the pixels of the rectangle. Never below 1, so that a flat region can be divided by it*/
	double deviation(long x, long y, long w, long h) const;

	/*Mean grey level of the blocks when the mask is put at location*/
	double blocksMean(const std::vector<MaskBlock> &b, const Point& location) const;

	/*
	(mean of the black blocks - mean of the white blocks)/sigma, sigma being the standard deviation of
	the window that is classified. It is signed, and it does not depend on the size of the window nor
	on the brightness and contrast of the image.
	*/
	double filter(const FeatureMask &fm, const Point& location, double sigma) const;

	/*The window is the whole image. It is the case of the training images*/
	double filter(const FeatureMask &fm) const;
};

/*Only used by the CUDA trainer, which still computes the old features: absolute and not normalised*/
class IntegralImageDev{
public:
    ulong* _data;
    Point _size;
    
	CUDA_CALLABLE_MEMBER_DEVICE IntegralImageDev(){};
    CUDA_CALLABLE_MEMBER_DEVICE IntegralImageDev(ulong* data,Point size):_data(data), _size(size){};

	CUDA_CALLABLE_MEMBER_DEVICE inline int outsideLimits(Point& p){return (p.y>=_size.y) || (p.y<0) || (p.x>=_size.x) || (p.x<0);};

	CUDA_CALLABLE_MEMBER_DEVICE long computeBlock(MaskBlockDev* b, ulong mask_length, Point location);
	CUDA_CALLABLE_MEMBER_DEVICE long getFromData(Point* points);
	CUDA_CALLABLE_MEMBER_DEVICE ulong filter(FeatureMaskDev* fm);
};

#endif
