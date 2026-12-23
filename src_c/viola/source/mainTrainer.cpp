#include <cstdio>
#include <stdexcept>

#include "../../classifier/headers/libclassifier.h"
#include "../../trainer/headers/libtrainer.h"
#include "../../util/headers/libutil.h"

int main(int argc, char* argv[]){
    try{
        if( Config::readInput(argc,argv)!=1) return 1;
        Logger::init("trainer");

        TrainerSetCrop tsm(Config::TRAINING_FACES_PATH, Config::VALIDATION_FACES_PATH, Config::TRAINING_SCENES_PATH, Config::VALIDATION_SCENES_PATH, Config::CLASSIFIER_FACES_TRAINING_SET_SIZE, Config::CLASSIFIER_FACES_VALIDATION_SET_SIZE,Config::CLASSIFIER_SCENES_TRAINING_SET_SIZE, Config::CLASSIFIER_SCENES_VALIDATION_SET_SIZE, Config::CLASSIFIER_SCENES_CROPS_FIRST_CLASSIFIER);

        //The cascade is saved after each stage, in STATES_PATH
        Trainer(&tsm).startTrainingCascade();
    }catch(const std::exception& e){
        fprintf(stderr,"%s\n",e.what());
        return 1;
    }
    return 0;
}
