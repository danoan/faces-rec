//AdaBoost, stage rates, crops, and the separation between training and validation
#include "check.h"

#include <memory>
#include <set>

#include "../trainer/headers/libtrainer.h"

static TrainingImage* image(Picture p, ulong tt){
    std::unique_ptr<IntegralImage> ii(p.integral());
    return new TrainingImage(ii->_data,ii->_size,tt);
}

/*Left half darker than the right one by diff grey levels*/
static Picture halves(int diff){
    Picture p(24,24,100);
    for(int y=0;y<24;y++) for(int x=0;x<24;x++) p.at(x,y) += (x>=12?diff:0) + ((x+y)%2?30:0);
    return p;
}

static void testBestThreshold(){
    //Every possible threshold is tried by hand, including repeated values and random weights
    Mask m = createMaskM2H(point(24,24));
    FeatureMask fm(m,point(0,0));

    for(int round=0;round<30;round++){
        TrainingSet ts;
        ts.init(1,0);
        for(int i=0;i<12;i++) ts._faces.push_back(image(halves((rand()%6)*10),FACE));
        for(int i=0;i<15;i++) ts._scenes.push_back(image(halves((rand()%6)*10+10),SCENE));

        ClassificationTable table;
        table.initTable(ts);
        std::vector<ClassificationTable::Row> rows;
        std::vector<FeatureMask> features(3,fm);
        table.sortImages(features,ts,2);
        CHECK(table.sorted());

        for(int step=0;step<3;step++){
            TableItem best = table.getBestTableItem(fm,ts,rows);

            //Sorting only once for all the rounds has to give the same cut
            TableItem again = table.getBestTableItem(2,fm,ts);
            CHECK_NEAR(again._error,best._error,1e-12);
            CHECK(again._direction==best._direction);
            CHECK_NEAR(again._filter_value,best._filter_value,1e-12);

            double smallest=1, claimed=0;
            std::vector<double> cuts(1,100.0);
            for(int i=0;i<ts.size();i++) cuts.push_back(ts.get(i)->filter(fm)+1e-6);
            for(int d=-1;d<=1;d+=2) for(size_t c=0;c<cuts.size();c++){
                double e=0;
                for(int i=0;i<ts.size();i++) if((h_function(ts.get(i)->filter(fm),d,cuts[c])==1)!=(ts.get(i)->_tt==FACE)) e+=table.weights()[i];
                smallest=std::min(smallest,e);
            }
            for(int i=0;i<ts.size();i++) if((h_function(ts.get(i)->filter(fm),best._direction,best._filter_value)==1)!=(ts.get(i)->_tt==FACE)) claimed+=table.weights()[i];

            CHECK_NEAR(best._error,smallest,1e-9);
            CHECK_NEAR(best._error,claimed,1e-9);      //The threshold really makes the error it says

            Hypothesy h(best._filter_value,best._direction,1,fm);
            table.updateWeights(0.5,h,ts);
            double total=0;
            for(int i=0;i<ts.size();i++) total+=table.weights()[i];
            CHECK_NEAR(total,1,1e-9);
        }
        ts.clear();
    }
}

static void testStageRates(){
    Mask m = createMaskM2H(point(24,24));
    Classifier stage;
    //Two votes: 2/3 for a dark left side, 1/3 for a very dark one
    Hypothesy a(-0.1,1,2,FeatureMask(m,point(0,0))), b(-1.5,1,1,FeatureMask(m,point(0,0)));
    stage.addHypothesy(a);
    stage.addHypothesy(b);

    TrainingSet vas;
    vas.init(1,0);
    for(int i=0;i<6;i++) vas._faces.push_back(image(halves(120),FACE));    //1
    for(int i=0;i<3;i++) vas._faces.push_back(image(halves(10),FACE));     //2/3
    vas._faces.push_back(image(halves(-50),FACE));                         //0
    for(int i=0;i<2;i++) vas._scenes.push_back(image(halves(10),SCENE));   //2/3
    for(int i=0;i<2;i++) vas._scenes.push_back(image(halves(-50),SCENE));  //0

    StageRates r = tuneStage(stage,vas,0.6);
    CHECK_NEAR(r.detection,0.6,1e-9); CHECK_NEAR(r.fp,0,1e-9);
    r = tuneStage(stage,vas,0.7);
    CHECK_NEAR(r.detection,0.9,1e-9); CHECK_NEAR(r.fp,0.5,1e-9); CHECK_NEAR(r.ac,2.0/3,1e-6);
    r = tuneStage(stage,vas,1.0);
    CHECK_NEAR(r.detection,1,1e-9); CHECK_NEAR(r.fp,1,1e-9);
    vas.clear();
}

static void testCrops(const std::string& folder){
    Picture p(27,25);
    for(int y=0;y<p.h;y++) for(int x=0;x<p.w;x++) p.at(x,y)=x+27*(y%9);
    p.write(folder+"/crops.pgm");

    //All 4x2 positions exactly once
    TID tid(folder+"/crops.pgm",point(27,25),1);
    std::set<std::pair<ulong,ulong> > seen;
    int total=0, read=0, theEnd=0;
    while(theEnd==0){
        total+=tid.loadNextCrops(3,read,theEnd,NULL);
        for(std::list<ulong**>::iterator it=tid._crops.begin();it!=tid._crops.end();it++) seen.insert(std::make_pair((*it)[0][0],(*it)[23][23]));
    }
    CHECK(total==8);
    CHECK(seen.size()==8);

    //Twice as small: an enlarged picture goes back to what it was
    Picture n = Picture::noise(24,24);
    n.enlarged(2).write(folder+"/double.pgm");
    TID half(folder+"/double.pgm",point(48,48),2);
    CHECK(half.loadNextCrops(5,read,theEnd,NULL)==1);
    std::unique_ptr<IntegralImage> ii(n.integral());
    ulong** crop = half._crops.front();
    for(int y=0;y<24;y++) for(int x=0;x<24;x++) CHECK(crop[y][x]==ii->_data[y][x]);
    half.release();

    //A crop found inside of the photo is accepted when it is looked at alone too, and none is forgotten
    Picture big = Picture::noise(50,40);
    big.write(folder+"/filter.pgm");
    CascadeClassifier cc;
    Classifier stage;
    Hypothesy h1(0.2,-1,1,FeatureMask(createMaskM2V(point(12,10)),point(5,7)));
    stage.addHypothesy(h1);
    cc.addClassifier(stage);

    int expected=0;
    for(int y=0;y<=16;y++) for(int x=0;x<=26;x++){
        Picture w(24,24);
        for(int a=0;a<24;a++) for(int b=0;b<24;b++) w.at(b,a)=big.at(x+b,y+a);
        std::unique_ptr<IntegralImage> alone(w.integral());
        expected+=cc.isFace(*alone);
    }
    TID filtered(folder+"/filter.pgm",point(50,40),1);
    int accepted=0, looked=0;
    theEnd=0;
    while(theEnd==0){
        accepted+=filtered.loadNextCrops(7,read,theEnd,&cc);
        looked+=read;
        for(std::list<ulong**>::iterator it=filtered._crops.begin();it!=filtered._crops.end();it++){
            IntegralImage alone(*it,point(24,24));
            CHECK(cc.isFace(alone)==1);
        }
    }
    CHECK(looked==27*17);
    CHECK(expected>0 && expected<looked);
    CHECK(accepted==expected);
}

static void testSetsStaySeparate(const std::string& folder){
    //Training scenes are dark and validation scenes bright, to tell them apart later
    for(int i=0;i<4;i++){
        char n[32]; sprintf(n,"/%d.pgm",i);
        Picture::noise(24,24).write(folder+"/train/faces"+n);
        Picture::noise(24,24).write(folder+"/valid/faces"+n);
        Picture::noise(60,60,100).write(folder+"/train/scenes"+n);
        Picture v = Picture::noise(60,60,100);
        for(size_t k=0;k<v.px.size();k++) v.px[k]+=150;
        v.write(folder+"/valid/scenes"+n);
    }

    TrainerSetCrop sets(folder+"/train/faces",folder+"/valid/faces",folder+"/train/scenes",folder+"/valid/scenes",4,4,50,40,60);
    sets.init(1,0);
    CHECK(sets.trs()._scenes.size()==60 && sets.vas()._scenes.size()==40);

    CascadeClassifier cc;
    Classifier stage;
    Hypothesy h(0,1,1,FeatureMask(createMaskM2V(point(24,24)),point(0,0)));
    stage.addHypothesy(h);
    cc.addClassifier(stage);

    CHECK(sets.resetSets(1,cc)==1);
    CHECK(sets.trs()._scenes.size()==50 && sets.vas()._scenes.size()==40);
    CHECK(sets.trs()._faces.size()==4);
    for(int i=0;i<sets.trs()._scenes.size();i++){
        IntegralImage& ii = *sets.trs()._scenes[i]->_ii;
        CHECK(ii.sum(0,0,24,24)<110*24*24);
        CHECK(cc.isFace(ii)==1);
    }
    for(int i=0;i<sets.vas()._scenes.size();i++){
        IntegralImage& ii = *sets.vas()._scenes[i]->_ii;
        CHECK(ii.sum(0,0,24,24)>140*24*24);
        CHECK(cc.isFace(ii)==1);
    }
    for(int i=0;i<sets.vas()._faces.size();i++) CHECK(cc.isFace(*sets.vas()._faces[i]->_ii)==1);

    //A cascade that refuses everything uses up all the images, and only then the training has to stop
    cc._classifiers[0]._ac = 1.1;
    CHECK(sets.resetSets(2,cc)==1);
    CHECK(sets.trs()._scenes.empty() && sets.vas()._scenes.empty());
    CHECK(sets.resetSets(3,cc)==-1);
}

int main(){
    srand(2);
    std::string folder = temporaryFolder();
    Config::ARDIS_WIDTH = Config::ARDIS_HEIGHT = 24;
    Config::LOG_PATH = folder+"/log";
    Config::RANDOM_SEED = 2;
    Logger::init("test");

    testBestThreshold();
    testStageRates();
    testCrops(folder);
    testSetsStaySeparate(folder);
    return report("trainer");
}
