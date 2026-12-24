#include "drawings.h"

#include <algorithm>
#include <cmath>
#include <functional>

uint64_t Random::next(){
    //splitmix64
    uint64_t z = (_state += 0x9E3779B97F4A7C15ull);
    z = (z ^ (z>>30))*0xBF58476D1CE4E5B9ull;
    z = (z ^ (z>>27))*0x94D049BB133111EBull;
    return z ^ (z>>31);
}

double Random::between(double a, double b){
    return a + (b-a)*((next()>>11)/9007199254740992.0);
}

int Random::below(int n){
    return (int) (next()%n);
}

/*A function that tells the grey level of a point. In a drawing, x and y go from 0 to 1*/
typedef std::function<double(double,double)> Shade;

static bool ellipse(double x, double y, double cx, double cy, double rx, double ry){
    double dx = (x-cx)/rx, dy = (y-cy)/ry;
    return dx*dx+dy*dy<=1;
}

static bool box(double x, double y, double x0, double y0, double x1, double y1){
    return x>=x0 && x<x1 && y>=y0 && y<y1;
}

static unsigned char level(double v){
    return (unsigned char) std::max(0.0,std::min(255.0,floor(v+0.5)));
}

/*Each pixel is the average of 4x4 points, so that the edges are smooth*/
static GreyImage paint(const Shade& shade, int side, Random& rnd, double noise){
    const int POINTS = 4;
    GreyImage image(side,side);
    for(int y=0;y<side;y++) for(int x=0;x<side;x++){
        double sum = 0;
        for(int i=0;i<POINTS;i++) for(int j=0;j<POINTS;j++) sum += shade((x+(j+0.5)/POINTS)/side,(y+(i+0.5)/POINTS)/side);
        image.pixels[y*side+x] = level(sum/(POINTS*POINTS) + rnd.between(-noise,noise));
    }
    return image;
}

/*Light from one side, and more or less of it*/
struct Light{
    double level, contrast, slope_x, slope_y;
    explicit Light(Random& rnd):level(rnd.between(95,150)),contrast(rnd.between(0.5,1.0)),slope_x(rnd.between(-35,35)),slope_y(rnd.between(-20,20)){};
    double operator()(double v, double x, double y) const{return level + contrast*(v-128) + slope_x*(x-0.5) + slope_y*(y-0.5);};
};

static Shade faceShade(Random& rnd){
    Light light(rnd);
    double dx = rnd.between(-0.04,0.04), dy = rnd.between(-0.04,0.04), zoom = rnd.between(0.93,1.08);
    double skin = rnd.between(120,205);             //Every shade of skin: only the parts that are darker matter
    double hair = rnd.between(15,skin-35), back = rnd.between(30,225);
    double eyes = skin-rnd.between(60,95), mouth = skin-rnd.between(35,75), brows = skin-rnd.between(30,70);
    double eye_y = rnd.between(0.36,0.41), eye_x = rnd.between(0.19,0.23), eye_w = rnd.between(0.10,0.13), eye_h = rnd.between(0.05,0.075);
    double mouth_y = rnd.between(0.74,0.79), mouth_w = rnd.between(0.14,0.22), mouth_h = rnd.between(0.03,0.055);
    double fringe = rnd.between(0.10,0.22), narrow = rnd.between(0.42,0.48);
    bool glasses = rnd.below(6)==0, beard = rnd.below(6)==0;

    return [=](double px, double py){
        double x = (px-0.5)/zoom+0.5-dx, y = (py-0.5)/zoom+0.5-dy;
        double v = back;
        if(ellipse(x,y,0.5,0.45,narrow+0.07,0.56)) v = hair;
        if(ellipse(x,y,0.5,0.55,narrow,0.53) && y>fringe) v = skin;
        else return light(v,px,py);

        double side = fabs(x-0.5);
        if(beard && y>0.66 && ellipse(x,y,0.5,0.55,narrow,0.53)) v = (skin+2*hair)/3;
        if(side>eye_x-eye_w && side<eye_x+eye_w && y>eye_y-0.12 && y<eye_y-0.08) v = brows;
        if(glasses && ellipse(side,y,eye_x,eye_y+0.01,eye_w+0.03,0.10)) v = skin-45;
        if(ellipse(side,y,eye_x,eye_y,eye_w,eye_h)) v = eyes;
        if(side<0.035 && y>0.42 && y<0.60) v = skin+18;                     //The nose catches the light
        if(ellipse(x,y,0.5,0.62,0.075,0.022)) v = skin-40;
        if(ellipse(x,y,0.5,mouth_y,mouth_w,mouth_h)) v = mouth;
        return light(v,px,py);
    };
}

GreyImage drawFace(Random& rnd, int side){
    Shade shade = faceShade(rnd);
    return paint(shade,side,rnd,5);
}

static Shade otherShade(Random& rnd){
    Light light(rnd);
    double a = rnd.between(20,235), b = a>128 ? rnd.between(10,a-60) : rnd.between(a+60,245);
    double s = rnd.between(0.05,0.2), t = rnd.between(0,1), u = rnd.between(0.25,0.75), w = rnd.between(0.25,0.75);

    switch(rnd.below(8)){
        case 0:{    //A face upside down
            Shade face = faceShade(rnd);
            return [=](double x, double y){return face(x,1-y);};
        }
        case 1:     //Stripes: a blind, a fence, a shirt
            return [=](double x, double y){return light(fmod((t<0.5?y:x)+t,2*s)<s ? a : b,x,y);};
        case 2:     //A window with four panes
            return [=](double x, double y){return light(fabs(x-u)<0.05 || fabs(y-w)<0.05 || x<0.06 || y<0.06 ? a : b,x,y);};
        case 3:     //A car seen from the front: dark windscreen, two lamps, a dark grille
            return [=](double x, double y){
                double v = 200;
                if(box(x,y,0.05,0.35,0.95,0.85)) v = 130+40*t;
                if(box(x,y,0.2,0.12,0.8,0.38)) v = 60;
                if(ellipse(fabs(x-0.5),y,0.33,0.55,0.08,0.07)) v = 235;
                if(box(x,y,0.35,0.6,0.65,0.72)) v = 45;
                if(box(fabs(x-0.5),y,0.27,0.85,0.42,1)) v = 25;
                return light(v,x,y);
            };
        case 4:     //A clock
            return [=](double x, double y){
                double v = b, r = sqrt((x-0.5)*(x-0.5)+(y-0.5)*(y-0.5));
                if(r<0.45) v = 60;
                if(r<0.39) v = 215;
                if(r<0.40 && (fabs((x-0.5)*(u-0.5)-(y-0.5)*(w-0.5))<0.006) && (x-0.5)*(w-0.5)+(y-0.5)*(u-0.5)>0) v = 40;
                if(box(x,y,0.48,0.2,0.52,0.52)) v = 40;
                return light(v,x,y);
            };
        case 5:     //A house: a dark roof, two windows, a door
            return [=](double x, double y){
                double v = 215;
                if(y>0.4 && box(x,y,0.1,0,0.9,1)) v = 165;
                if(y>0.08 && y<0.42 && fabs(x-0.5)<(y-0.04)*1.3) v = 75;
                if(box(fabs(x-0.5),y,0.14,0.52,0.30,0.68)) v = 60+60*t;
                if(box(x,y,0.42,0.72,0.58,1)) v = 50;
                return light(v,x,y);
            };
        case 6:     //Leaves, or a crowd: blobs
            return [=](double x, double y){return light(sin(x*18*(0.5+s*4)+t*9)+cos(y*18*(0.5+u)+w*9+3*sin(x*7))>0.2 ? a : b,x,y);};
        default:    //A box over a table
            return [=](double x, double y){
                double v = y<u ? a : (a+b)/2;
                if(box(x,y,t*0.5,w-0.2,t*0.5+0.2+2*s,w+0.25)) v = b;
                return light(v,x,y);
            };
    }
}

GreyImage drawOther(Random& rnd, int side){
    Shade shade = otherShade(rnd);
    return paint(shade,side,rnd,5);
}

static void paste(GreyImage& picture, const GreyImage& image, int x0, int y0, bool round){
    double r = image.width/2.0;
    for(int y=0;y<image.height;y++) for(int x=0;x<image.width;x++){
        //A face is pasted without the corners. The frame goes from ear to ear
        if(round && !ellipse(x+0.5,y+0.5,r,r,r*1.04,r*1.12)) continue;
        if(x0+x<picture.width && y0+y<picture.height) picture.pixels[(size_t) (y0+y)*picture.width+x0+x] = image.pixels[y*image.width+x];
    }
}

GreyImage drawPicture(Random& rnd, int width, int height, int faces, std::vector<int>& boxes){
    GreyImage picture(width,height);
    double wall = rnd.between(110,190), slope = rnd.between(-50,50), floor_y = height*rnd.between(0.7,0.85), floor = rnd.between(50,110);
    for(int y=0;y<height;y++) for(int x=0;x<width;x++){
        double v = (y<floor_y ? wall : floor) + slope*(1.0*x/width-0.5);
        picture.pixels[(size_t) y*width+x] = level(v+rnd.between(-5,5));
    }

    //Nothing is put on top of something else, for the student to see what each thing is
    std::vector<int> used;
    int smallest = std::min(width,height)/6, largest = std::min(width,height)/3;
    int others = width*height/(largest*largest)/2;
    for(int i=0;i<faces+others;i++){
        for(int attempt=0;attempt<200;attempt++){
            int side = smallest + rnd.below(largest-smallest+1);
            int x = 2+rnd.below(width-side-4), y = 2+rnd.below(height-side-4);
            bool free = true;
            for(size_t k=0;k<used.size();k+=3) free = free && (x>=used[k]+used[k+2]+4 || used[k]>=x+side+4 || y>=used[k+1]+used[k+2]+4 || used[k+1]>=y+side+4);
            if(!free) continue;

            bool is_face = i<faces;
            paste(picture,is_face ? drawFace(rnd,side) : drawOther(rnd,side),x,y,is_face);
            int b[] = {x,y,side};
            used.insert(used.end(),b,b+3);
            if(is_face) boxes.insert(boxes.end(),b,b+3);
            break;
        }
    }
    return picture;
}

