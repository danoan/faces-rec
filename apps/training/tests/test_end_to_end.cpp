//Trains a cascade on drawn faces, then looks for faces of several sizes in new images
#include "check.h"

#include <algorithm>

#include "detector/headers/libdetector.h"
#include "trainer/headers/libtrainer.h"

static int uniform(int a, int b){ return a+rand()%(b-a+1); }
static int grey(double v){ return std::max(0,std::min(255,(int) v)); }

/*
Two dark eyes and a dark mouth on a lighter face, with random contrast, brightness and noise. The
features are also up to 12% larger or smaller: the windows of the detector grow by 25%, so the
cascade has to accept a face that is that far from the size of the window.
*/
static Picture face(int size){
    double u = size/24.0, contrast = uniform(40,120)/100.0, light = uniform(70,150);
    double zoom = uniform(88,112)/100.0, dx = uniform(-10,10)/10.0, dy = uniform(-10,10)/10.0;
    Picture p(size,size);
    for(int y=0;y<size;y++) for(int x=0;x<size;x++){
        double fx=(x/u-12)/zoom+12-dx, fy=(y/u-12)/zoom+12-dy, v=40;
        bool eye = fy>=6 && fy<10 && ((fx>=4 && fx<9) || (fx>=15 && fx<20));
        bool mouth = fy>=16 && fy<19 && fx>=7 && fx<17;
        if(eye) v=-60;
        if(mouth) v=-40;
        p.at(x,y) = grey(light+contrast*v+uniform(-6,6));
    }
    return p;
}

/*Rectangles of random greys over a gradient*/
static Picture scene(int w, int h){
    Picture p(w,h);
    double gx=uniform(-50,50)/(1.0*w), gy=uniform(-50,50)/(1.0*h), base=uniform(80,170);
    for(int y=0;y<h;y++) for(int x=0;x<w;x++) p.at(x,y) = grey(base+gx*x+gy*y);
    for(int i=0;i<w*h/250;i++){
        int rw=uniform(2,30), rh=uniform(2,30), x0=uniform(0,w-3), y0=uniform(0,h-3), v=uniform(10,245);
        for(int y=y0;y<std::min(h,y0+rh);y++) for(int x=x0;x<std::min(w,x0+rw);x++) p.at(x,y)=v;
    }
    for(size_t i=0;i<p.px.size();i++) p.px[i]=grey(p.px[i]+uniform(-6,6));
    return p;
}

int main(){
    srand(3);
    std::string folder = temporaryFolder();
    Config::LOG_PATH = folder+"/log";
    Config::STATES_PATH = folder+"/states";
    Config::RANDOM_SEED = 3;
    Logger::init("test");

    Config::ARDIS_WIDTH = Config::ARDIS_HEIGHT = 24;
    Config::CLASSIFIER_SHIFT_STEP = 2;
    Config::CLASSIFIER_SUBWINDOW_START_WIDTH = Config::CLASSIFIER_SUBWINDOW_START_HEIGHT = 4;
    Config::CLASSIFIER_FINAL_FALSE_POSITIVE_RATE = 1e-5;
    Config::CLASSIFIER_FINAL_DETECTION_RATE = 0.95;
    Config::CLASSIFIER_STAGE_MAX_FALSE_POSITIVE_RATE = 0.4;
    Config::CLASSIFIER_MAX_HYPOTHESIS_PER_STAGE = 25;
    Config::CLASSIFIER_MAX_STAGES = 12;

    for(int i=0;i<300;i++) face(24).write(folder+"/train/faces/"+std::to_string(i)+".pgm");
    for(int i=0;i<200;i++) face(24).write(folder+"/valid/faces/"+std::to_string(i)+".pgm");
    for(int i=0;i<25;i++) scene(250,200).write(folder+"/train/scenes/"+std::to_string(i)+".pgm");
    for(int i=0;i<25;i++) scene(250,200).write(folder+"/valid/scenes/"+std::to_string(i)+".pgm");

    Config::CLASSIFIER_FACES_TRAINING_SET_SIZE = 300;
    Config::CLASSIFIER_FACES_VALIDATION_SET_SIZE = 200;
    Config::CLASSIFIER_SCENES_TRAINING_SET_SIZE = 500;
    Config::CLASSIFIER_SCENES_VALIDATION_SET_SIZE = 500;
    Config::CLASSIFIER_SCENES_CROPS_FIRST_CLASSIFIER = 1000;

    TrainingOptions options = configuredTraining();
    FolderImages images(folder+"/train/faces",folder+"/valid/faces",folder+"/train/scenes",folder+"/valid/scenes",options.training_faces,options.validation_faces);
    ConsoleListener listener;
    TrainerSetCrop sets(&images,options,&listener);
    Trainer trainer(&sets,options,&listener);
    CascadeClassifier cc = trainer.startTrainingCascade();

    CHECK(trainer._det_rate>=0.95);
    CHECK(trainer._fp_rate<1e-3);

    //New images, with faces from 24 to 96 pixels
    const int sizes[] = {24,36,60,96};
    int planted=0, found=0, wrong=0, nimages=12;
    Detector detector(point(24,24));
    for(int i=0;i<nimages;i++){
        Picture p = scene(320,220);
        std::vector<Detection> truth;
        int x=5;
        for(int s=0;s<4;s++){
            Picture f = face(sizes[s]);
            int y=uniform(2,p.h-f.h-2);
            for(int a=0;a<f.h;a++) for(int b=0;b<f.w;b++) p.at(x+b,y+a)=f.at(b,a);
            Detection d = {x,y,f.w,f.h,0,0};
            truth.push_back(d);
            x+=f.w+15;
        }

        IntegralImage* ii = p.integral();
        std::vector<Detection> detections = detector.detect(cc,*ii);
        for(size_t a=0;a<detections.size();a++) for(size_t b=0;b<a;b++) CHECK(overlap(detections[a],detections[b])<=0.3);
        delete ii;

        planted+=truth.size();
        int hits=0;
        for(size_t t=0;t<truth.size();t++) for(size_t d=0;d<detections.size();d++) if(overlap(truth[t],detections[d])>=0.5){ hits++; break; }
        found+=hits;
        wrong+=detections.size()-hits;
    }
    printf("found %d of %d faces, %.2f false positives per image\n",found,planted,1.0*wrong/nimages);
    CHECK(found>=0.85*planted);
    CHECK(wrong<=1.0*nimages);

    //The cascade that was passed is still at its original size
    CHECK(cc._classifiers[0]._hypothesis[0]._fm._mask._size.x==cc._classifiers[0]._hypothesis[0]._fm._original_size.x);
    return report("end to end");
}
