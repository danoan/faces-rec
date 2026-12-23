#ifndef __FACEDETECT_BASIC__
#define __FACEDETECT_BASIC__

#include <cmath>
#include <iostream>
#include <string>

typedef unsigned long int ulong;

typedef struct{
	ulong x;
	ulong y;
} Point;

typedef struct{
	Point points[4];
	ulong w,h;
} Block;

inline Point computeSubwindowSize(Point wr,double ce){
    Point p;
    p.y = (int) ( floor(wr.y*ce) );
    p.x = (int) ( floor(wr.x*ce) );

    return p;
};

class Subwindow{
public:
    int _x;
    int _y;

    Point _size;
    int _cur_ng;
    double _ce;

    Subwindow(){};
    Subwindow(int x, int y, Point wr, double ce, int ng):_x(x),_y(y),_size(computeSubwindowSize(wr,ce)),_cur_ng(ng),_ce(ce){};

    inline int x(){return _x;};
    inline int y(){return _y;};

    inline Point size(){return _size;};
    inline double ce(){return _ce;};

    inline void cropBox(int* box){
        box[0]=_x;
        box[1]=_y;
        box[2]=_x + _size.x;
        box[3]=_y + _size.y;
    };
};

#endif
