#ifndef __TRAINER_SET_MANAGER__
#define __TRAINER_SET_MANAGER__

#include "../../classifier/headers/classifier.h"
#include "trainingSet.h"
#include "stageRates.h"

class TrainerSetManager{
public:
    virtual ~TrainerSetManager(){};
    virtual void init(int featuresNumber, int bufferSize) = 0;

    /*
    Prepares the sets for the next stage: only the scenes that fool the cascade stay, and new ones that
    fool it too are added. The validation faces that the cascade misses leave. Training and validation
    images are never mixed. Returns -1 if there is nothing left to go on with.
    */
    virtual int resetSets(int stage, ClassifierInterface& cc) = 0;

    virtual TrainingSet& trs() = 0;
    virtual TrainingSet& vas() = 0;
};

#endif