#include "../headers/trainerSetStatic.h"

TrainerSetStatic::TrainerSetStatic(std::string faces_training_path, std::string faces_validation_path, std::string scenes_training_path, std::string scenes_validation_path):_training_group_number(0),_validation_group_number(0),_theEnd(0){
    _faces_training_path = faces_training_path;
    _faces_validation_path = faces_validation_path;
    _scenes_training_path = scenes_training_path;
    _scenes_validation_path = scenes_validation_path;
}

void TrainerSetStatic::init(int featuresNumber, int bufferSize){
    _trs.init(featuresNumber,bufferSize);
    _vas.init(featuresNumber,0);

    loadAndStoreFaces(_faces_training_path,_trs);
    loadAndStoreFaces(_faces_validation_path,_vas);

    scanGroups(_scenes_training_path,_training_group_paths);
    scanGroups(_scenes_validation_path,_validation_group_paths);

    loadAndStoreScenes(currentTrainingGroupPath(),_trs);
    loadAndStoreScenes(currentValidationGroupPath(),_vas);

    Logger::debug->log("Image Sets TS_FACES %d\nTS_SCENES %d\n",_trs._faces.size(),_trs._scenes.size());

}

void TrainerSetStatic::scanGroups(std::string groupsPath, std::vector<std::string>& container){
    std::vector<std::string> dir_paths;

    int r = getAllDirectories(groupsPath,dir_paths);
    for(int i=0;i<dir_paths.size();i++){
        char group_name[10];
        sprintf(group_name,"group_%d",i);
        container.push_back( groupsPath + "/" + std::string(group_name) + "/crop" );
    }

    for(int i=0;i<container.size();i++){
        dir_paths.clear();
        r = getAllDirectories(container[i],dir_paths);
        container[i] = dir_paths[0];
    }


    if(r==-1){
        printf("Erro leitura de diretorios de Grupos\n");
        exit(1);
    } 
}

std::string TrainerSetStatic::currentTrainingGroupPath(){
    return _training_group_paths[_training_group_number];
}

std::string TrainerSetStatic::currentValidationGroupPath(){
    return _validation_group_paths[_validation_group_number];
}

int TrainerSetStatic::loadAndStoreFaces(std::string dir_path,TrainingSet& ts){
    std::vector<std::string> file_paths;
    int r = getAllFiles(dir_path,file_paths);
    for(int i=0;i<file_paths.size();i++){
        ts.addFace( TID(file_paths[i]) );
    }

    return r;
}

int TrainerSetStatic::loadAndStoreScenes(std::string dir_path,TrainingSet& ts, ClassifierInterface& cc){
    std::vector<std::string> file_paths;
    int r = getAllFiles(dir_path,file_paths);
    for(int i=0;i<file_paths.size();i++){        
        ts.addScene( TID(file_paths[i]), cc);
    }

    return r;
}

int TrainerSetStatic::loadAndStoreScenes(std::string dir_path,TrainingSet& ts){
    std::vector<std::string> file_paths;
    int r = getAllFiles(dir_path,file_paths);
    for(int i=0;i<file_paths.size();i++){
        ts.addScene( TID(file_paths[i]));
    }

    return r;
}

int TrainerSetStatic::resetSets(int stage, ClassifierInterface& cc){
    if(_theEnd==1) return -1;

    TrainingSet::keepAccepted(_trs._scenes,cc);
    TrainingSet::keepAccepted(_vas._scenes,cc);
    TrainingSet::keepAccepted(_vas._faces,cc);
    Logger::debug->log("(FP: TRAINING %d VALIDATION %d)\n",(int) _trs._scenes.size(),(int) _vas._scenes.size());

    while(_trs._scenes.size()<Config::CLASSIFIER_SCENES_TRAINING_SET_SIZE){
        _training_group_number++;
        if(_training_group_number>=_training_group_paths.size()){
            _theEnd=1;
            printf("REACH END OF THE GROUP\n");
            break;
        }
        loadAndStoreScenes(currentTrainingGroupPath(),_trs,cc);
    }

    while(_vas._scenes.size()<Config::CLASSIFIER_SCENES_VALIDATION_SET_SIZE && _validation_group_number+1<_validation_group_paths.size()){
        _validation_group_number++;
        loadAndStoreScenes(currentValidationGroupPath(),_vas,cc);
    }

    return 1;
}
