#ifndef __TRAINER_SET_STATIC__
#define __TRAINER_SET_STATIC__

#include <string>
#include <vector>
#include "trainerSetManager.h"
#include "trainingSet.h"
#include "../../classifier/headers/libclassifier.h"
#include "../../util/headers/directory.h"

class TrainerSetStatic:public TrainerSetManager{
private:
    int loadAndStoreFaces(std::string dir_path, TrainingSet& ts);
    int loadAndStoreScenes(std::string dir_path, TrainingSet& ts);
    int loadAndStoreScenes(std::string dir_path, TrainingSet& ts, ClassifierInterface& cc);


    std::string currentValidationGroupPath();
    std::string currentTrainingGroupPath();
    void scanGroups(std::string groupsPath, std::vector<std::string>& container);

    std::vector<std::string> _training_group_paths;
    std::vector<std::string> _validation_group_paths;

    std::string _faces_training_path;
    std::string _faces_validation_path;
    std::string _scenes_training_path;
    std::string _scenes_validation_path;    

    int _training_group_number;
    int _validation_group_number;
    int _theEnd;

    TrainingSet _trs;
    TrainingSet _vas;    
public:
    TrainerSetStatic(){};
    TrainerSetStatic(std::string, std::string, std::string, std::string);
    void init(int featuresNumber, int bufferSize);

    int resetSets(int stage, ClassifierInterface& cc);

    TrainingSet& trs(){return _trs;};
    TrainingSet& vas(){return _vas;};
};

#endif