#ifndef __TRAINER_SET_CROP__
#define __TRAINER_SET_CROP__

#include <vector>
#include "classifier/headers/classifier.h"
#include "imageSource.h"
#include "trainerSetManager.h"
#include "trainingListener.h"
#include "trainingOptions.h"
#include "trainingSet.h"

/*Crops the scenes while the cascade is trained*/
class TrainerSetCrop:public TrainerSetManager{
private:
    ImageSource* _source;
    TrainingOptions _options;
    TrainingListener* _listener;

    TrainingSet _trs;
    TrainingSet _vas;

    std::vector<TID> _tid_training;
    std::vector<TID> _tid_validation;

    std::vector<TID> _buffer_training;
    std::vector<TID> _buffer_validation;

    int _theEnd;
    long _totalRead;

    int chargeBuffer(std::vector<TID>& vtid, std::vector<TID>& buffer, int n);
    void loadFaces(ImageSource::Group group, int n, TrainingSet& ts);
    void loadScenes(ImageSource::Group group, std::vector<TID>& vtid);
    int generateCrops(std::vector<TID>& vtid,int imgIndex, int ncrops, int& totalGen, const ClassifierInterface* cc);
    int addSceneCrops(bool training, int n, const ClassifierInterface* cc);

public:
    /*source and listener have to exist while this object does. listener may be NULL*/
    TrainerSetCrop(ImageSource* source, const TrainingOptions& options, TrainingListener* listener=NULL);
    ~TrainerSetCrop();
    void init();

    int resetSets(int stage, ClassifierInterface& cc);

    TrainingSet& trs(){return _trs;};
    TrainingSet& vas(){return _vas;};
};

#endif
