/*How the windows accepted by the cascade are merged into one box for each face*/
#include "check.h"

#include "../detector/headers/libdetector.h"

static Detection box(int x, int y, int side, double score, int merged){
    Detection d = {x,y,side,side,score,merged};
    return d;
}

static std::vector<Detection> list(const Detection& a, const Detection& b){
    std::vector<Detection> v;
    v.push_back(a);
    v.push_back(b);
    return v;
}

static void testOverlap(){
    CHECK_NEAR(overlap(box(0,0,10,0,1),box(0,0,10,0,1)),1,1e-12);
    CHECK_NEAR(overlap(box(0,0,10,0,1),box(5,0,10,0,1)),50/150.0,1e-12);
    CHECK_NEAR(overlap(box(0,0,10,0,1),box(10,0,10,0,1)),0,1e-12);      //Only touching
}

static void testSameFace(){
    //The best score wins and takes the windows of the other, in any order
    std::vector<Detection> r = suppressOverlaps(list(box(0,0,80,0.1,2),box(4,4,80,0.3,3)),0.3);
    CHECK(r.size()==1);
    CHECK(r[0].x==4 && r[0].merged==5);

    CHECK(suppressOverlaps(list(box(0,0,80,0.1,2),box(100,0,80,0.3,3)),0.3).size()==2);
}

static void testNested(){
    //A mouth in a face. It overlaps too little for suppressOverlaps, whatever its score is
    Detection face = box(0,0,80,0.2,20);
    Detection mouth = box(25,45,30,0.4,8);
    CHECK(suppressOverlaps(list(face,mouth),0.3).size()==2);

    std::vector<Detection> r = suppressNested(list(mouth,face));
    CHECK(r.size()==1);
    CHECK(r[0].w==80);

    //A few more windows are not enough for the mouth to win...
    mouth.merged=30;
    r = suppressNested(list(mouth,face));
    CHECK(r.size()==1 && r[0].w==80);

    //...but a face with many windows wins over a large box, accepted once, that has it inside
    Detection small_face = box(100,100,40,0.2,30);
    r = suppressNested(list(box(80,80,120,0.1,1),small_face));
    CHECK(r.size()==1 && r[0].w==40);

    //Less than half inside: two faces side by side. The best score comes first
    r = suppressNested(list(box(0,0,80,0.1,9),box(60,10,60,0.3,2)));
    CHECK(r.size()==2);
    CHECK(r[0].score>r[1].score);

    CHECK(suppressNested(std::vector<Detection>()).empty());
}

int main(){
    testOverlap();
    testSameFace();
    testNested();
    return report("detector");
}
