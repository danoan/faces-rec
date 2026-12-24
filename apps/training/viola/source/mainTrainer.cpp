#include <cstdio>
#include <stdexcept>

#include "trainer/headers/libtrainer.h"
#include "util/headers/libutil.h"

int main(int argc, char* argv[]){
    try{
        if( Config::readInput(argc,argv)!=1) return 1;
        Logger::init("trainer");

        TrainingOptions options = configuredTraining();
        FolderImages images(Config::TRAINING_FACES_PATH,Config::VALIDATION_FACES_PATH,Config::TRAINING_SCENES_PATH,Config::VALIDATION_SCENES_PATH,options.training_faces,options.validation_faces);

        //The cascade is saved after each stage, in STATES_PATH
        ConsoleListener listener;
        TrainerSetCrop sets(&images,options,&listener);
        Trainer trainer(&sets,options,&listener);
        CascadeClassifier cascade = trainer.startTrainingCascade();

        int features=0;
        for(size_t i=0;i<cascade._classifiers.size();i++) features += cascade._classifiers[i]._hypothesis.size();
        printf("CASCADE: %d stages, %d features. On the validation set: FP %g (wanted %g), DETECTION %.4f (wanted %.4f)\n",(int) cascade._classifiers.size(),features,trainer._fp_rate,options.false_positives,trainer._det_rate,options.detection);
    }catch(const std::exception& e){
        fprintf(stderr,"%s\n",e.what());
        return 1;
    }
    return 0;
}
