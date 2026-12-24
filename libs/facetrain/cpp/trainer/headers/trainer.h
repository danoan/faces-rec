#ifndef __TRAINER__
#define __TRAINER__

#include "classificationTable.h"
#include "trainerSetManager.h"
#include "trainingListener.h"
#include "trainingOptions.h"
#include "trainingSet.h"

#include "classifier/headers/libclassifier.h"
#include "features/headers/libfeatures.h"

class Trainer{
public:
    /*Why the training ended*/
    enum Reason{
        REACHED,            //The false positive rate that was asked for
        MAX_STAGES,
        NO_IMPROVEMENT,     //The features cannot tell the images that are left apart
        NO_IMAGES,          //Too few images are left to train or to validate with
        CANCELLED
    };

private:
    TrainingOptions _options;
    TrainingListener* _listener;

    int _stage_number;
    Reason _reason;

    /*Adds features until the stage rejects enough scenes or reaches its limit of features*/
    Classifier trainStage(double min_detection, StageRates& rates);

public:
    ClassificationTable _ct;
    FacesFeatureFactory _facesFactory;
    TrainerSetManager* _tsm;

    double _fp_rate;    //Of the cascade trained so far, on the validation set
    double _det_rate;

    /*tsm and listener have to exist while this object does. listener may be NULL. Throws std::invalid_argument if the options are not good*/
    Trainer(TrainerSetManager* tsm, const TrainingOptions& options, TrainingListener* listener=NULL);

    CascadeClassifier startTrainingCascade();
    Reason reason() const{return _reason;};

    /*One AdaBoost round. False if no feature is better than chance any more. error: of the feature that was added*/
    bool keepTraining(Classifier& cl, double* error=NULL);
};

#endif
