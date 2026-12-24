#include "../headers/trainerSetCrop.h"

#include <algorithm>
#include <ctime>
#include <sstream>
#include <stdexcept>

static const int BUFFER_SIZE = 10;          //How many scenes are open at the same time
static const int CROPS_PER_TURN = 50;       //How many crops are taken from a scene before going to another one

static TrainingListener nobody;

TrainerSetCrop::TrainerSetCrop(ImageSource* source, const TrainingOptions& options, TrainingListener* listener):_source(source),_options(options),_listener(listener==NULL?&nobody:listener),_theEnd(0),_totalRead(0){
    srand(_options.seed<0 ? time(NULL) : _options.seed);
}

TrainerSetCrop::~TrainerSetCrop(){
    for(size_t i=0;i<_buffer_training.size();i++) _buffer_training[i].release();
    for(size_t i=0;i<_buffer_validation.size();i++) _buffer_validation[i].release();
}

void TrainerSetCrop::init(){
    loadFaces(ImageSource::TRAINING_FACES,_options.training_faces,_trs);
    loadFaces(ImageSource::VALIDATION_FACES,_options.validation_faces,_vas);

    loadScenes(ImageSource::TRAINING_SCENES,_tid_training);
    loadScenes(ImageSource::VALIDATION_SCENES,_tid_validation);

    addSceneCrops(true,_options.first_scenes,NULL);
    addSceneCrops(false,_options.validation_scenes,NULL);
}

void TrainerSetCrop::loadFaces(ImageSource::Group group, int n, TrainingSet& ts){
    n = std::min(n,_source->count(group));
    for(int i=0;i<n && !_listener->cancelled();i++){
        GreyImage image = _source->load(group,i);
        if(image.width!=(int) _options.window.x || image.height!=(int) _options.window.y){
            std::ostringstream msg;
            msg << _source->name(group,i) << " is " << image.width << "x" << image.height << " but the cascade is trained with " << _options.window.x << "x" << _options.window.y << " images";
            throw std::runtime_error(msg.str());
        }
        ts.addFace(image);
    }
}

void TrainerSetCrop::loadScenes(ImageSource::Group group, std::vector<TID>& vtid){
    int n = _source->count(group);
    for(int i=0;i<n;i++){
        //Each image is also used in smaller sizes, as the detector looks for faces of every size
        Point size = _source->size(group,i);
        for(double scale=1; size.x/scale>=_options.window.x && size.y/scale>=_options.window.y; scale*=1.25){
            vtid.push_back( TID(_source,group,i,size,scale,_options.window) );
        }
    }
    if(vtid.empty()) throw std::runtime_error(group==ImageSource::TRAINING_SCENES ? "There is no training scene to crop" : "There is no validation scene to crop");
}

int TrainerSetCrop::chargeBuffer(std::vector<TID>& vtid, std::vector<TID>& buffer, int n){
    if(vtid.empty()) return -1;
    for(int i=0;i<n && !vtid.empty();i++){
        int img_index = rand() % vtid.size();
        buffer.push_back( vtid[img_index] );
        vtid.erase( vtid.begin() + img_index );
    }
    return 1;
}

int TrainerSetCrop::generateCrops(std::vector<TID>& vtid,int imgIndex, int ncrops, int& totalGen, const ClassifierInterface* cc){
    int theEnd;
    int windowsRead = 0;
    totalGen = vtid[imgIndex].loadNextCrops(ncrops,windowsRead,theEnd,cc);

    _totalRead+=windowsRead;

    if(theEnd==1){
        vtid.erase(vtid.begin()+imgIndex);
        return -1;
    }

    return 1;
}

/*Returns -1 if there are no more scenes*/
int TrainerSetCrop::addSceneCrops(bool training, int n, const ClassifierInterface* cc){
    std::vector<TID>& vtid = training ? _tid_training : _tid_validation;
    std::vector<TID>& buffer = training ? _buffer_training : _buffer_validation;
    TrainingSet& ts = training ? _trs : _vas;

    _listener->searchingScenes(training,ts._scenes.size(),n,_totalRead);

    int total = 0;
    int result = 1;
    while(total<n && !_listener->cancelled()){
        if(buffer.empty() && chargeBuffer(vtid,buffer,BUFFER_SIZE)==-1){
            result = -1;
            break;
        }

        int img_index = rand() % buffer.size();
        int totalGen;
        if( generateCrops(buffer,img_index,std::min(CROPS_PER_TURN,n-total),totalGen,cc)==1 ){
            total+=totalGen;
            ts.addScenes(buffer[img_index]);
            buffer[img_index].freeCrops();
        }
    }

    _listener->foundScenes(training,ts._scenes.size(),n,total);
    return result;
}

int TrainerSetCrop::resetSets(int stage, ClassifierInterface& cc){
    if(_theEnd==1) return -1;

    TrainingSet::keepAccepted(_trs._scenes,cc);
    TrainingSet::keepAccepted(_vas._scenes,cc);
    TrainingSet::keepAccepted(_vas._faces,cc);

    if( addSceneCrops(true,_options.training_scenes - (int) _trs._scenes.size(),&cc) == -1){
        _theEnd = 1;
        _listener->message("REACH END OF THE GROUP");
    }
    addSceneCrops(false,_options.validation_scenes - (int) _vas._scenes.size(),&cc);
    return 1;
}
