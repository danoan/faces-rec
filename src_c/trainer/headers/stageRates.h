#ifndef __STAGE_RATES__
#define __STAGE_RATES__

#include "../../classifier/headers/classifier.h"
#include "trainingSet.h"

/*What a stage does on the validation images that got through the stages before it*/
struct StageRates{
    double ac;          //Acceptance coefficient
    double fp;          //Share of the scenes taken for faces
    double detection;   //Share of the faces recognised

    StageRates():ac(0.5),fp(1.0),detection(1.0){};
};

/*
Finds the highest acceptance coefficient with which the stage still recognises min_detection of the
validation faces, and measures the rates with it.
*/
StageRates tuneStage(const Classifier& stage, TrainingSet& validation, double min_detection);

#endif
