#ifndef __TRAINER__
#define __TRAINER__

#include <string>
#include "trainingImage.h"
#include "classificationTable.h"
#include "trainingSet.h"
#include "trainerSetManager.h"

#include "../../classifier/headers/libclassifier.h"
#include "../../feature/headers/libfeature.h"
#include "../../util/headers/libutil.h"

class Trainer{
private:
    double _final_fp_rate;
    double _final_det_rate;

    double _max_fp_rate;
    double _min_det_rate;

    int _stage_number;
    Point _ardis;    

    void inputInfo();

    /*Adds features until the stage rejects enough scenes or reaches its limit of features*/
    Classifier trainStage(double min_detection, StageRates& rates);

public:
    ClassificationTable _ct;
    FacesFeatureFactory _facesFactory;
    TrainerSetManager* _tsm;

    double _fp_rate;    //Of the cascade trained so far, on the validation set
    double _det_rate;

    Trainer(TrainerSetManager* tsm);

    CascadeClassifier startTrainingCascade();

    /*One AdaBoost round. False if no feature is better than chance any more*/
    bool keepTraining(Classifier& cl);
};

#endif
