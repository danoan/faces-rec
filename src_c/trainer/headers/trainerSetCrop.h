#ifndef __TRAINER_SET_CROP__
#define __TRAINER_SET_CROP__

#include <string>
#include <vector>
#include "../../classifier/headers/classifier.h"
#include "../../util/headers/directory.h"
#include "trainingSet.h"
#include "trainerSetManager.h"

class TrainerSetCrop:public TrainerSetManager{
private:

    std::string _faces_training_path;
    std::string _faces_validation_path;
    std::string _scenes_training_path;
    std::string _scenes_validation_path;

    TrainingSet _trs;
    TrainingSet _vas;

    std::vector<TID> _tid_training;
    std::vector<TID> _tid_validation;

    std::vector<TID> _buffer_training;
    std::vector<TID> _buffer_validation;

    int _nFacesTraining;
    int _nFacesValidation;
    int _ncropsScenesTraining;
    int _ncropsScenesValidation;
    int _firstClassifierScenesCrops;

    int _theEnd;
    long _totalRead;

    int chargeBuffer(std::vector<TID>& vtid, std::vector<TID>& buffer, int n);

public:
    TrainerSetCrop(std::string faces_training_path, std::string faces_validation_path, std::string scenes_training_path, std::string scenes_validation_path, int nFacesTraining, int nFacesValidation, int ncropsScenesTraining, int ncropsScenesValidation, int firstClassifierScenesCrops);
    ~TrainerSetCrop();
    void init(int featuresNumber, int bufferSize);

    int loadAndStoreFaces(std::string dir_path,int n,TrainingSet& ts);
    int loadScenes(std::string dir_path,std::vector<TID>& vtid);
    int generateCrops(std::vector<TID>& vtid,int imgIndex, int ncrops, int& totalGen, const ClassifierInterface* cc);
    int addSceneCrops(std::vector<TID>& vtid,std::vector<TID>& buffer,int n,TrainingSet& ts, const ClassifierInterface* cc);

    int resetSets(int stage, ClassifierInterface& cc);

    TrainingSet& trs(){return _trs;};
    TrainingSet& vas(){return _vas;};
};

#endif
