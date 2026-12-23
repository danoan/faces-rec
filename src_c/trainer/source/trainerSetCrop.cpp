#include "../headers/trainerSetCrop.h"

#include <stdexcept>

TrainerSetCrop::TrainerSetCrop(std::string faces_training_path, std::string faces_validation_path, std::string scenes_training_path, std::string scenes_validation_path, int nFacesTraining, int nFacesValidation, int ncropsScenesTraining, int ncropsScenesValidation, int firstClassifierScenesCrops){
    _faces_training_path = faces_training_path;
    _faces_validation_path = faces_validation_path;
    _scenes_training_path = scenes_training_path;
    _scenes_validation_path = scenes_validation_path;

    _nFacesTraining = nFacesTraining;
    _nFacesValidation = nFacesValidation;
    _ncropsScenesTraining = ncropsScenesTraining;
    _ncropsScenesValidation = ncropsScenesValidation;
    _firstClassifierScenesCrops = firstClassifierScenesCrops;

    _totalRead = 0;
    _theEnd = 0;

    srand(Config::RANDOM_SEED<0 ? time(NULL) : Config::RANDOM_SEED);
}

TrainerSetCrop::~TrainerSetCrop(){
    for(size_t i=0;i<_buffer_training.size();i++) _buffer_training[i].release();
    for(size_t i=0;i<_buffer_validation.size();i++) _buffer_validation[i].release();
}

void TrainerSetCrop::init(int featuresNumber, int bufferSize){
    _trs.init(featuresNumber,bufferSize*1.0);
    _vas.init(featuresNumber,bufferSize*1.0);

    loadAndStoreFaces(_faces_training_path,_nFacesTraining,_trs);
    loadAndStoreFaces(_faces_validation_path,_nFacesValidation,_vas);

    printf("Load Scenes %s \n %s\n", _scenes_training_path.c_str(), _scenes_validation_path.c_str());
    loadScenes(_scenes_training_path,_tid_training);
    loadScenes(_scenes_validation_path,_tid_validation);

    printf("AddScenesCrop\n");
    addSceneCrops(_tid_training,_buffer_training,_firstClassifierScenesCrops,_trs,NULL);
    addSceneCrops(_tid_validation,_buffer_validation,_ncropsScenesValidation,_vas,NULL);
}

int TrainerSetCrop::loadAndStoreFaces(std::string dir_path,int n,TrainingSet& ts){
    std::vector<std::string> file_paths;
    int r = getFiles(dir_path,n,file_paths);
    for(int i=0;i<file_paths.size();i++){
        ts.addFace( TID(file_paths[i]) );
    }

    return r;
}

int TrainerSetCrop::loadScenes(std::string dir_path,std::vector<TID>& vtid){
    std::vector<std::string> file_paths;
	int r = getAllFiles(dir_path,file_paths);
	//int r = getFiles(dir_path,1000,file_paths);
    for(int i=0;i<file_paths.size();i++){
        //Each image is also used in smaller sizes, as the detector looks for faces of every size
        Point size;
        getSize(file_paths[i].c_str(),&size);
        for(double scale=1; size.x/scale>=Config::ARDIS_WIDTH && size.y/scale>=Config::ARDIS_HEIGHT; scale*=1.25){
            vtid.push_back( TID(file_paths[i],size,scale) );
        }
    }
    if(vtid.empty()) throw std::runtime_error("No scene to crop in " + dir_path);
    return r;
}

int TrainerSetCrop::chargeBuffer(std::vector<TID>& vtid, std::vector<TID>& buffer, int n){
    int buffer_size=0;    

    if(vtid.size()==0) return -1;
    while(buffer_size<n){
        if(vtid.size()==0) break;

        int img_index = rand() % vtid.size();
        buffer.push_back( vtid[img_index] );

        vtid.erase( vtid.begin() + img_index );
        buffer_size+=1;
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

int TrainerSetCrop::addSceneCrops(std::vector<TID>& vtid,std::vector<TID>& buffer, int n,TrainingSet& ts, const ClassifierInterface* cc){
    printf("BEFORE DIFF:: Scenes %d N %d TOTAL READ: %ld \n",(int) ts._scenes.size(),n,_totalRead);

    int total = 0;
    int diff = n - total;
    while(diff>0){

        if(buffer.size()==0){
            if(chargeBuffer(vtid,buffer, Config::CLASSIFIER_SET_CROP_BUFFER_SIZE)==-1){
                printf("AFTER DIFF:: Total Crops %d Scenes %d N %d Diff %d \n",total,(int) ts._scenes.size(),n,n-total);        
                return -1;  
            }
        }

        int img_index = rand() % buffer.size();
        int totalGen;
        int wantGen;
        if(Config::CLASSIFIER_SET_CROP_ELEMENTS_PER_WINDOW<diff) wantGen = Config::CLASSIFIER_SET_CROP_ELEMENTS_PER_WINDOW;
        else wantGen = diff;

        if( generateCrops(buffer,img_index,wantGen,totalGen,cc)==1 ){
            total+=totalGen;
            ts.addScene(buffer[img_index]);
            buffer[img_index].freeCrops();
        }

        diff = n-total;        
    }

    printf("AFTER DIFF:: Total Crops %d Scenes %d N %d Diff %d \n",total,(int) ts._scenes.size(),n,n-total);

    return 1;
}

int TrainerSetCrop::resetSets(int stage, ClassifierInterface& cc){
    if(_theEnd==1) return -1;

    TrainingSet::keepAccepted(_trs._scenes,cc);
    TrainingSet::keepAccepted(_vas._scenes,cc);
    TrainingSet::keepAccepted(_vas._faces,cc);
    Logger::debug->log("(FP: TRAINING %d VALIDATION %d)\n",(int) _trs._scenes.size(),(int) _vas._scenes.size());

    if( addSceneCrops(_tid_training,_buffer_training,_ncropsScenesTraining - (int) _trs._scenes.size(),_trs,&cc) == -1){
        _theEnd = 1;
        printf("REACH END OF THE GROUP\n");
    }
    addSceneCrops(_tid_validation,_buffer_validation,_ncropsScenesValidation - (int) _vas._scenes.size(),_vas,&cc);

    Logger::debug->log("TOTAL IMAGES READ: %.0f\n",(double) _totalRead);
    return 1;
}
