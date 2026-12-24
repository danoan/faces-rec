#ifndef __TRAINING_LISTENER__
#define __TRAINING_LISTENER__

#include <string>

#include "classifier/headers/libclassifier.h"
#include "stageRates.h"

struct StageInfo{
    int number;             //From 0
    int features;
    int total_features;     //Of the cascade
    int images;             //It was trained with
    double false_positives; //Of the cascade so far, on the validation images
    double detection;
};

/*Tells what the training is doing, and lets it be stopped. Every method does nothing unless it is replaced*/
class TrainingListener{
public:
    virtual ~TrainingListener(){};

    /*Asked often. If it is true, the training ends with the stages that were already done*/
    virtual bool cancelled(){return false;};

    virtual void started(int features){};
    virtual void stageStarted(int number){};

    /*A feature was added to the stage. rates: of the stage alone, with it*/
    virtual void featureAdded(int stage, int features, const Hypothesy& h, double error, const StageRates& rates){};
    virtual void stageDone(const StageInfo& stage, const CascadeClassifier& cascade){};

    /*Scenes that fool the cascade are needed. have: how many there are already. looked: how many crops were looked at, in all*/
    virtual void searchingScenes(bool training, int have, int wanted, long looked){};
    virtual void foundScenes(bool training, int have, int wanted, int found){};

    virtual void message(const std::string& text){};
};

#endif
