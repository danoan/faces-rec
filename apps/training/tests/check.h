#ifndef __CHECK__
#define __CHECK__

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <unistd.h>
#include <vector>

#include "util/headers/libutil.h"
#include "classifier/headers/libclassifier.h"
#include "features/headers/libfeatures.h"

static int failures = 0;

#define CHECK(c) do{ if(!(c)){ failures++; printf("FAIL %s:%d: %s\n",__FILE__,__LINE__,#c); } }while(0)
#define CHECK_NEAR(a,b,tol) do{ double va=(a), vb=(b); if(!(std::fabs(va-vb)<=(tol))){ failures++; printf("FAIL %s:%d: %s = %g, %s = %g\n",__FILE__,__LINE__,#a,va,#b,vb); } }while(0)

inline int report(const char* name){
    printf("%s: %s\n",name,failures==0?"OK":"FAILED");
    return failures==0?0:1;
}

/*A grey image that can be written and turned into an integral image*/
struct Picture{
    int w,h;
    std::vector<int> px;

    Picture(int w, int h, int v=0):w(w),h(h),px(w*h,v){};
    int& at(int x, int y){return px[y*w+x];};

    static Picture noise(int w, int h, int max=256){
        Picture p(w,h);
        for(size_t i=0;i<p.px.size();i++) p.px[i]=rand()%max;
        return p;
    }

    Picture enlarged(int f){
        Picture p(w*f,h*f);
        for(int y=0;y<p.h;y++) for(int x=0;x<p.w;x++) p.at(x,y)=at(x/f,y/f);
        return p;
    }

    void write(std::string path){
        makeParentDirs(path);
        FILE* f = fopen(path.c_str(),"wb");
        fprintf(f,"P5\n%d %d\n255\n",w,h);
        for(size_t i=0;i<px.size();i++) fputc(px[i],f);
        fclose(f);
    }

    /*The caller has to delete it*/
    IntegralImage* integral(){
        ulong** data = (ulong**) malloc(sizeof(ulong*)*h);
        for(int y=0;y<h;y++){
            data[y] = (ulong*) malloc(sizeof(ulong)*w);
            ulong line=0;
            for(int x=0;x<w;x++){
                line+=at(x,y);
                data[y][x] = line + (y>0?data[y-1][x]:0);
            }
        }
        Point size; size.x=w; size.y=h;
        IntegralImage* ii = new IntegralImage(data,size);
        freeImgData(data,size);
        return ii;
    }
};

inline Point point(ulong x, ulong y){ Point p; p.x=x; p.y=y; return p; }

/*A new folder for the files of a test, deleted when the program ends*/
static std::string temporary_folder;

inline void deleteTemporaryFolder(){
    if(system(("rm -rf '" + temporary_folder + "'").c_str())!=0) printf("could not delete %s\n",temporary_folder.c_str());
}

inline std::string temporaryFolder(){
    char path[] = "/tmp/faces-rec-test-XXXXXX";
    if(mkdtemp(path)==NULL){ perror("mkdtemp"); exit(1); }
    temporary_folder = path;
    atexit(deleteTemporaryFolder);
    return path;
}

#endif
