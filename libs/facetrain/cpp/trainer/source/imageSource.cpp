#include "../headers/imageSource.h"

#include <algorithm>

std::string ImageSource::name(Group group, int index){
    static const char* names[] = {"training face","validation face","training scene","validation scene"};
    return std::string(names[group]) + " " + std::to_string(index);
}

GreyImage shrink(const GreyImage& image, double factor){
    if(factor<=1) return image;

    GreyImage small((int) (image.width/factor),(int) (image.height/factor));
    for(int y=0;y<small.height;y++){
        int y0 = (int) (y*factor), y1 = std::min((int) ((y+1)*factor),image.height);
        for(int x=0;x<small.width;x++){
            int x0 = (int) (x*factor), x1 = std::min((int) ((x+1)*factor),image.width);
            ulong sum=0, n=(ulong) (y1-y0)*(x1-x0);
            for(int i=y0;i<y1;i++) for(int j=x0;j<x1;j++) sum += image.pixels[(size_t) i*image.width+j];
            small.pixels[(size_t) y*small.width+x] = (sum + n/2)/n;
        }
    }
    return small;
}
