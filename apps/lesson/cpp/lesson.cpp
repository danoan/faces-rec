#include "lesson.h"

#include <algorithm>
#include <memory>
#include <stdexcept>

#include "classifier/headers/libclassifier.h"
#include "detector/headers/libdetector.h"
#include "drawings.h"
#include "trainer/headers/libtrainer.h"

static const int SIDE = 24;
static const Point WINDOW = {SIDE,SIDE};

static std::vector<double> out;
static GreyImage drawing;
static GreyImage image;
static std::unique_ptr<IntegralImage> integral;

const double* lesson_out(void){ return out.data(); }

/*Drawings*/

const unsigned char* lesson_draw_face(int seed, int side){
    Random rnd(seed);
    drawing = drawFace(rnd,side);
    return drawing.pixels.data();
}

const unsigned char* lesson_draw_other(int seed, int side){
    Random rnd(seed);
    drawing = drawOther(rnd,side);
    return drawing.pixels.data();
}

const unsigned char* lesson_draw_picture(int seed, int width, int height, int faces){
    Random rnd(seed);
    std::vector<int> boxes;
    drawing = drawPicture(rnd,width,height,faces,boxes);
    return drawing.pixels.data();
}

/*One image*/

unsigned char* lesson_pixels(int width, int height){
    integral.reset();
    image = GreyImage(width,height);
    return image.pixels.data();
}

void lesson_use(void){
    integral.reset(new IntegralImage(image.pixels.data(),image.width,image.height));
}

int lesson_table(void){
    out.clear();
    for(int y=0;y<image.height;y++) for(int x=0;x<image.width;x++) out.push_back(integral->data()[y][x]);
    return out.size();
}

double lesson_sum(int x, int y, int w, int h){
    return integral->sum(x,y,w,h);
}

double lesson_slow_sum(int x, int y, int w, int h){
    long total = 0;
    for(int i=y;i<y+h;i++) for(int j=x;j<x+w;j++) total += image.pixels[(size_t) i*image.width+j];
    return total;
}

double lesson_repeat(int slow, int x, int y, int w, int h, int times){
    double total = 0;
    for(int i=0;i<times;i++){
        int moved = i%(image.width-w+1);        //Another place each time, or the compiler would do it only once
        total += slow ? lesson_slow_sum(moved,y,w,h) : lesson_sum(moved,y,w,h);
    }
    return total;
}

/*Features*/

static bool fits(int type, int x, int y, int w, int h){
    static const int MIN_WIDTH[] = {2,1,3,1,2}, MIN_HEIGHT[] = {1,2,1,3,2};
    return type>=0 && type<5 && x>=0 && y>=0 && w>=MIN_WIDTH[type] && h>=MIN_HEIGHT[type] && x+w<=SIDE && y+h<=SIDE;
}

static FeatureMask feature(int type, int x, int y, int w, int h){
    Point size = {(ulong) w,(ulong) h}, location = {(ulong) x,(ulong) y};
    return FeatureMask(Mask(size,type)._createMask(size),location);
}

static void addFeature(const FeatureMask& fm){
    const double values[] = {(double) fm._original_mask._createMaskId,(double) fm._original_location.x,(double) fm._original_location.y,
        (double) fm._original_size.x,(double) fm._original_size.y};
    out.insert(out.end(),values,values+5);
}

int lesson_blocks(int type, int w, int h){
    out.clear();
    if(!fits(type,0,0,w,h)) return 0;
    FeatureMask fm = feature(type,0,0,w,h);
    for(int black=1;black>=0;black--){
        const std::vector<MaskBlock>& blocks = black ? fm._mask._black : fm._mask._white;
        for(size_t i=0;i<blocks.size();i++){
            const double values[] = {(double) black,(double) blocks[i]._points[0].x,(double) blocks[i]._points[0].y,(double) blocks[i]._w,(double) blocks[i]._h};
            out.insert(out.end(),values,values+5);
        }
    }
    return out.size();
}

int lesson_feature(int type, int x, int y, int w, int h, int wx, int wy, int side){
    out.clear();
    if(!fits(type,x,y,w,h) || side<SIDE || wx<0 || wy<0 || wx+side>image.width || wy+side>image.height) return 0;

    double scale = 1.0*side/SIDE;
    FeatureMask fm = feature(type,x,y,w,h);
    fm.resizeMask(scale);
    Subwindow window(wx,wy,WINDOW,scale,0);
    Point at = fm.locationIn(window);
    double sigma = integral->deviation(wx,wy,side,side);

    out.push_back(integral->blocksMean(fm._mask._black,at));
    out.push_back(integral->blocksMean(fm._mask._white,at));
    out.push_back(sigma);
    out.push_back(integral->filter(fm,at,sigma));
    return out.size();
}

/*Learning. Only the two simplest types of feature, and large, or the first rule would already get everything right*/

/*Images that are drawn while the cascade is trained*/
class DrawnSet:public TrainerSetManager{
private:
    Random _rnd;
    int _faces, _others;
    bool _crops;
    TrainingSet _trs, _vas;

    struct Picture{ std::shared_ptr<IntegralImage> integral; std::vector<int> faces; };
    std::vector<Picture> _pictures[2];      //To train and to validate with

    /*The square of the picture, made smaller. Each pixel is the average of a block, that the table of the sums gives*/
    static GreyImage crop(const Picture& p, int x0, int y0, int side){
        GreyImage small(SIDE,SIDE);
        for(int y=0;y<SIDE;y++) for(int x=0;x<SIDE;x++){
            int xa = x*side/SIDE, ya = y*side/SIDE, w = (x+1)*side/SIDE-xa, h = (y+1)*side/SIDE-ya;
            small.pixels[y*SIDE+x] = (p.integral->sum(x0+xa,y0+ya,w,h)+w*h/2)/(w*h);
        }
        return small;
    }

    static bool onFace(const Picture& p, int x, int y, int side){
        for(size_t i=0;i<p.faces.size();i+=3){
            Detection face = {p.faces[i],p.faces[i+1],p.faces[i+2],p.faces[i+2],0,1}, window = {x,y,side,side,0,1};
            if(overlap(face,window)>0.3) return true;
        }
        return false;
    }

    GreyImage other(int group, bool drawn){
        if(drawn) return drawOther(_rnd,SIDE);
        while(true){
            const Picture& p = _pictures[group][ _rnd.below(_pictures[group].size()) ];
            const Point& size = p.integral->_size;
            int side = SIDE + _rnd.below(size.y/2-SIDE);
            int x = _rnd.below(size.x-side), y = _rnd.below(size.y-side);
            if(!onFace(p,x,y,side)) return crop(p,x,y,side);
        }
    }

    /*Others that fool the cascade. Looks at a limited number, as after some stages they are rare*/
    void fill(int group, ClassifierInterface* cc){
        TrainingSet& ts = group==0 ? _trs : _vas;
        for(int i=0;i<20000 && (int) ts._scenes.size()<_others;i++){
            GreyImage image = other(group,!_crops || i<_others/2);
            std::unique_ptr<TrainingImage> t(new TrainingImage(image.pixels.data(),SIDE,SIDE,SCENE));
            if(cc==NULL || cc->isFace(*(t->_ii))) ts._scenes.push_back(t.release());
        }
    }

public:
    /*crops: also use pieces of pictures, which is what a detector finds in a photo*/
    DrawnSet(int faces, int others, int seed, bool crops):_rnd(seed),_faces(faces),_others(others),_crops(crops){};

    void init(){
        for(int group=0;group<2;group++){
            if(_crops) for(int i=0;i<20;i++){
                Picture p;
                GreyImage image = drawPicture(_rnd,240,180,2,p.faces);
                p.integral.reset(new IntegralImage(image.pixels.data(),image.width,image.height));
                _pictures[group].push_back(p);
            }
            for(int i=0;i<_faces;i++) (group==0 ? _trs : _vas).addFace(drawFace(_rnd,SIDE));
            fill(group,NULL);
        }
    }

    int resetSets(int stage, ClassifierInterface& cc){
        TrainingSet::keepAccepted(_trs._scenes,cc);
        TrainingSet::keepAccepted(_vas._scenes,cc);
        TrainingSet::keepAccepted(_vas._faces,cc);
        fill(0,&cc);
        fill(1,&cc);
        return _trs._scenes.empty() || _vas._scenes.empty() ? -1 : 0;
    }

    TrainingSet& trs(){return _trs;};
    TrainingSet& vas(){return _vas;};
};

static TrainingOptions options(int step, int smallest){
    TrainingOptions o;
    o.window = WINDOW;
    o.step = step;
    o.smallest_width = o.smallest_height = smallest;
    o.threads = 1;
    return o;
}

/*Of the cascade that the page trains*/
static TrainingOptions cascadeOptions(){
    return options(4,8);
}

static std::unique_ptr<DrawnSet> set;
static std::unique_ptr<Trainer> trainer;
static Classifier learned;

int lesson_training(int faces, int others, int seed){
    trainer.reset();
    learned = Classifier();
    set.reset(new DrawnSet(faces,others,seed,false));
    trainer.reset(new Trainer(set.get(),options(4,12)));
    std::vector<FeatureMask>& all = trainer->_facesFactory._facesFeatures;
    all.erase(std::remove_if(all.begin(),all.end(),[](const FeatureMask& fm){return fm._original_mask._createMaskId>1;}),all.end());
    trainer->_ct.initTable(set->trs());
    return set->trs().size();
}

const unsigned char* lesson_training_image(int i){
    const IntegralImage& ii = *(set->trs().get(i)->_ii);
    drawing = GreyImage(SIDE,SIDE);
    for(int y=0;y<SIDE;y++) for(int x=0;x<SIDE;x++) drawing.pixels[y*SIDE+x] = ii.sum(x,y,1,1);
    return drawing.pixels.data();
}

int lesson_values(int type, int x, int y, int w, int h){
    out.clear();
    if(!fits(type,x,y,w,h)) return 0;
    FeatureMask fm = feature(type,x,y,w,h);
    for(int i=0;i<set->trs().size();i++) out.push_back( set->trs().get(i)->filter(fm) );
    return out.size();
}

int lesson_rule(int type, int x, int y, int w, int h, double threshold, int direction){
    lesson_values(type,x,y,w,h);
    for(size_t i=0;i<out.size();i++) out[i] = h_function(out[i],direction,threshold);
    return out.size();
}

int lesson_best_cut(int type, int x, int y, int w, int h){
    out.clear();
    if(!fits(type,x,y,w,h)) return 0;
    ClassificationTable equal;      //All the images with the same weight, whatever was learned
    equal.initTable(set->trs());
    std::vector<ClassificationTable::Row> rows;
    TableItem best = equal.getBestTableItem(feature(type,x,y,w,h),set->trs(),rows);
    out.push_back(best._filter_value);
    out.push_back(best._direction);
    out.push_back(best._error);
    return out.size();
}

int lesson_best_feature(void){
    ClassificationTable equal;
    equal.initTable(set->trs());
    const std::vector<FeatureMask>& features = trainer->_facesFactory._facesFeatures;
    std::vector<ClassificationTable::Row> rows;
    size_t best = 0;
    double error = 1;
    for(size_t i=0;i<features.size();i++){
        TableItem item = equal.getBestTableItem(features[i],set->trs(),rows);
        if(item._error<error){
            error = item._error;
            best = i;
        }
    }
    out.clear();
    addFeature(features[best]);
    out.push_back(features.size());
    return out.size();
}

int lesson_list(void){
    TrainingOptions o = cascadeOptions();
    FacesFeatureFactory factory(o.window,o.step,o.smallest_width,o.smallest_height);
    out.clear();
    for(size_t i=0;i<factory._facesFeatures.size();i++) addFeature(factory._facesFeatures[i]);
    return out.size();
}

int lesson_rounds(void){
    learned = Classifier();
    trainer->_ct.initTable(set->trs());
    trainer->_ct.sortImages(trainer->_facesFactory._facesFeatures,set->trs(),1);
    return trainer->_facesFactory._facesFeatures.size();
}

int lesson_round(void){
    out.clear();
    double error;
    if(!trainer->keepTraining(learned,&error)) return 0;
    const Hypothesy& h = learned._hypothesis.back();
    addFeature(h._fm);
    out.push_back(h._threshold);
    out.push_back(h._direction);
    out.push_back(h._alpha);
    out.push_back(error);
    return out.size();
}

int lesson_weights(void){
    out = trainer->_ct.weights();
    return out.size();
}

int lesson_votes(void){
    out.clear();
    for(int i=0;i<set->trs().size();i++) out.push_back( learned.votes(*(set->trs().get(i)->_ii),Subwindow(0,0,WINDOW,1,1)) );
    return out.size();
}

/*Cascades*/

static CascadeClassifier cascades[2];

class Stages:public TrainingListener{
public:
    void stageDone(const StageInfo& s, const CascadeClassifier& cascade){
        const double values[] = {(double) s.features,cascade._classifiers.back()._ac,s.false_positives,s.detection};
        out.insert(out.end(),values,values+4);
    }
};

int lesson_train_cascade(int seed){
    TrainingOptions o = cascadeOptions();
    o.max_stages = 10;
    o.max_features = 25;
    o.false_positives = 1e-5;
    o.stage_detection = 0.995;
    o.stage_false_positives = 0.4;

    out.clear();
    Stages stages;
    DrawnSet images(250,250,seed,true);
    Trainer t(&images,o,&stages);
    cascades[0] = t.startTrainingCascade();
    return out.size();
}

int lesson_load(int cascade, const char* path){
    try{
        cascades[cascade].load(path);
        return cascades[cascade]._classifiers.size();
    }catch(const std::exception& e){
        cascades[cascade] = CascadeClassifier();
        return -1;
    }
}

int lesson_save(int cascade, const char* path){
    try{
        cascades[cascade].save(path);
        return 0;
    }catch(const std::exception& e){
        return -1;
    }
}

int lesson_stage(int cascade, int stage){
    out.clear();
    const std::vector<Classifier>& stages = cascades[cascade]._classifiers;
    if(stage<0 || stage>=(int) stages.size()) return 0;
    for(size_t i=0;i<stages[stage]._hypothesis.size();i++){
        addFeature(stages[stage]._hypothesis[i]._fm);
        out.push_back(stages[stage]._hypothesis[i]._alpha);
    }
    return out.size();
}

int lesson_window(int cascade, int x, int y, int side){
    out.clear();
    if(cascades[cascade]._classifiers.empty() || side<SIDE || x<0 || y<0 || x+side>image.width || y+side>image.height) return 0;

    CascadeClassifier resized(cascades[cascade]);
    double scale = 1.0*side/SIDE;
    resized.resize(scale);
    Subwindow window(x,y,WINDOW,scale,0);
    for(size_t i=0;i<resized._classifiers.size();i++){
        double score;
        bool passes = resized._classifiers[i].evaluate(*integral,window,-1,&score);
        out.push_back(score+resized._classifiers[i]._ac);
        out.push_back(resized._classifiers[i]._ac);
        if(!passes) break;
    }
    return out.size();
}

int lesson_scan(int cascade, int min_face){
    out.clear();
    if(cascades[cascade]._classifiers.empty()) return 0;

    SubwindowGenerator generator(integral->_size,WINDOW,1,min_face);
    std::vector<double> scales = generator.scales(0);
    for(size_t s=0;s<scales.size();s++){
        CascadeClassifier resized(cascades[cascade]);
        resized.resize(scales[s]);
        Subwindow window(0,0,WINDOW,scales[s],s);
        int side = window._size.x, step = generator.step(scales[s]);
        for(window._y=0;window._y+side<=image.height;window._y+=step) for(window._x=0;window._x+side<=image.width;window._x+=step){
            size_t passed = 0;
            double score;
            while(passed<resized._classifiers.size() && resized._classifiers[passed].evaluate(*integral,window,-1,&score)) passed++;
            const double values[] = {(double) window._x,(double) window._y,(double) side,(double) passed};
            out.insert(out.end(),values,values+4);
        }
    }
    return out.size();
}

int lesson_find(int cascade, int min_face, int all){
    out.clear();
    if(cascades[cascade]._classifiers.empty()) return 0;
    Detector detector(WINDOW,min_face);
    std::vector<Detection> found = all ? detector.acceptedWindows(cascades[cascade],*integral) : detector.detect(cascades[cascade],*integral);
    for(size_t i=0;i<found.size();i++){
        const double values[] = {(double) found[i].x,(double) found[i].y,(double) found[i].w,(double) found[i].merged};
        out.insert(out.end(),values,values+4);
    }
    return out.size();
}

int lesson_groups(int cascade, int min_face){
    static const double MAX_OVERLAP = 0.3;      //The one of Detector
    out.clear();
    if(cascades[cascade]._classifiers.empty()) return 0;
    std::vector<Detection> windows = Detector(WINDOW,min_face).acceptedWindows(cascades[cascade],*integral);
    std::stable_sort(windows.begin(),windows.end(),[](const Detection& a, const Detection& b){return a.score>b.score;});

    //As suppressOverlaps does, but without forgetting the windows that join a group
    std::vector<Detection> best;
    for(size_t i=0;i<windows.size();i++){
        size_t k=0;
        while(k<best.size() && overlap(best[k],windows[i])<=MAX_OVERLAP) k++;
        if(k==best.size()) best.push_back(windows[i]);
        const double values[] = {(double) windows[i].x,(double) windows[i].y,(double) windows[i].w,(double) k};
        out.insert(out.end(),values,values+4);
    }
    return out.size();
}
