//Integral image, features, classifier and cascade files
#include "check.h"

#include <fstream>
#include <memory>
#include <stdexcept>

typedef std::unique_ptr<IntegralImage> II;

static double bruteMean(Picture& p, const std::vector<MaskBlock>& blocks, Point at){
    double total=0, n=0;
    for(size_t b=0;b<blocks.size();b++)
        for(int y=blocks[b]._points[0].y;y<=blocks[b]._points[3].y;y++)
            for(int x=blocks[b]._points[0].x;x<=blocks[b]._points[3].x;x++){ total+=p.at(at.x+x,at.y+y); n++; }
    return total/n;
}

static double bruteDeviation(Picture& p, int x0, int y0, int w, int h){
    double s=0, s2=0;
    for(int y=y0;y<y0+h;y++) for(int x=x0;x<x0+w;x++){ s+=p.at(x,y); s2+=1.0*p.at(x,y)*p.at(x,y); }
    return sqrt(s2/(w*h)-s*s/(w*h)/(w*h));
}

static void testIntegralImage(const std::string& folder){
    Picture p = Picture::noise(37,29);
    p.write(folder+"/noise.pgm");

    II built(p.integral());
    II read(loadIntegralImage(folder+"/noise.pgm"));
    const IntegralImage& loaded = *read;
    CHECK(loaded._size.x==37 && loaded._size.y==29);
    for(int y=0;y<p.h;y++) for(int x=0;x<p.w;x++) if(built->_data[y][x]!=loaded._data[y][x]){ CHECK(!"loaded image differs from its pixels"); return; }

    for(int i=0;i<200;i++){
        int x=rand()%30, y=rand()%20, w=1+rand()%(37-x), h=1+rand()%(29-y);
        long s=0;
        for(int a=y;a<y+h;a++) for(int b=x;b<x+w;b++) s+=p.at(b,a);
        CHECK(built->sum(x,y,w,h)==s);
        CHECK_NEAR(built->deviation(x,y,w,h),std::max(1.0,bruteDeviation(p,x,y,w,h)),1e-6);
    }

    bool refused=false;
    try{ loadIntegralImage(folder+"/missing.pgm"); }catch(const std::runtime_error&){ refused=true; }
    CHECK(refused);
}

static void testFeatures(FacesFeatureFactory& fff){
    Picture small = Picture::noise(24,24,120);
    Picture big = small.enlarged(3);
    Picture bright = small;
    for(size_t i=0;i<bright.px.size();i++) bright.px[i] = bright.px[i]*2+10;
    Picture negative = small;
    for(size_t i=0;i<negative.px.size();i++) negative.px[i] = 200-negative.px[i];

    II is(small.integral()), ib(big.integral()), il(bright.integral()), in(negative.integral());
    double sigma = bruteDeviation(small,0,0,24,24);
    Subwindow sw3(0,0,point(24,24),3,0);

    int positive=0, below=0;
    for(size_t i=0;i<fff._facesFeatures.size();i+=7){
        FeatureMask fm = fff._facesFeatures[i];
        double v = is->filter(fm);
        CHECK_NEAR(v,(bruteMean(small,fm._mask._black,fm._location)-bruteMean(small,fm._mask._white,fm._location))/sigma,1e-9);
        (v>0?positive:below)++;

        CHECK_NEAR(il->filter(fm),v,1e-9);      //Brightness and contrast
        CHECK_NEAR(in->filter(fm),-v,1e-9);     //Dark and light swapped

        FeatureMask fm3 = fm;                   //Size of the window
        fm3.resizeMask(3);
        if(fm._mask._size.x%6==0 && fm._mask._size.y%6==0) CHECK_NEAR(ib->filter(fm3,fm3.locationIn(sw3),ib->deviation(0,0,72,72)),v,1e-9);
    }
    CHECK(positive>0 && below>0);

    //At any scale the blocks stay inside of the window
    for(double ce=1;ce<4;ce*=1.25){
        Subwindow sw(0,0,point(24,24),ce,0);
        for(size_t i=0;i<fff._facesFeatures.size();i+=11){
            FeatureMask fm = fff._facesFeatures[i];
            fm.resizeMask(ce);
            Point at = fm.locationIn(sw);
            CHECK(at.x+fm._mask._size.x<=sw._size.x && at.y+fm._mask._size.y<=sw._size.y);
        }
    }
}

static CascadeClassifier randomCascade(FacesFeatureFactory& fff){
    CascadeClassifier cc;
    for(int s=0;s<3;s++){
        Classifier c;
        c.ardis(point(24,24));
        c._ac = 0.1+rand()/(3.0*RAND_MAX);
        for(int i=0;i<5;i++){
            Hypothesy h(rand()/(1.0*RAND_MAX)-0.5,rand()%2?1:-1,0.1+rand()/(1.0*RAND_MAX),fff._facesFeatures[rand()%fff._facesFeatures.size()]);
            c.addHypothesy(h);
        }
        cc.addClassifier(c);
    }
    return cc;
}

static void testCascade(FacesFeatureFactory& fff, const std::string& folder){
    CascadeClassifier cc = randomCascade(fff), loaded;
    cc.save(folder+"/cascade");
    loaded.load(folder+"/cascade");
    loaded.load(folder+"/cascade");     //Loading twice does not add the stages twice
    CHECK(loaded._classifiers.size()==3);

    int faces=0;
    for(int i=0;i<300;i++){
        Picture p = Picture::noise(24,24);
        II ii(p.integral());
        double a=0,b=0;
        CHECK(cc.evaluate(*ii,Subwindow(0,0,point(24,24),1,0),-1,&a)==loaded.evaluate(*ii,Subwindow(0,0,point(24,24),1,0),-1,&b));
        CHECK(a==b);
        faces+=cc.isFace(*ii);
        CHECK(cc.isFace(*ii,0.0)==1);
        CHECK(cc.isFace(*ii,1.1)==0);
    }
    CHECK(faces>0 && faces<300);

    std::ofstream((folder+"/old").c_str()) << "10\n0.1\n24\n24\n2\n";
    std::ofstream((folder+"/cut").c_str()) << "faces-rec-cascade-2\n3\n0.5\n24\n";
    const char* bad[] = {"/old","/cut","/missing"};
    for(int i=0;i<3;i++){
        bool refused=false;
        try{ CascadeClassifier().load(folder+bad[i]); }catch(const std::runtime_error&){ refused=true; }
        CHECK(refused);
    }
}

int main(){
    srand(1);
    Config::ARDIS_WIDTH = Config::ARDIS_HEIGHT = 24;
    Config::CLASSIFIER_SHIFT_STEP = 2;
    std::string folder = temporaryFolder();
    TrainingOptions o = configuredTraining();
    FacesFeatureFactory fff(o.window,o.step,o.smallest_width,o.smallest_height);

    testIntegralImage(folder);
    testFeatures(fff);
    testCascade(fff,folder);
    return report("classifier");
}
