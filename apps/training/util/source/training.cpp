#include "../headers/training.h"

#include <sstream>

#include "../headers/basic.h"
#include "../headers/config.h"
#include "../headers/directory.h"
#include "../headers/image.h"

TrainingOptions configuredTraining(){
    TrainingOptions o;
    o.window.x = Config::ARDIS_WIDTH;
    o.window.y = Config::ARDIS_HEIGHT;
    o.step = Config::CLASSIFIER_SHIFT_STEP;
    o.smallest_width = Config::CLASSIFIER_SUBWINDOW_START_WIDTH;
    o.smallest_height = Config::CLASSIFIER_SUBWINDOW_START_HEIGHT;
    o.false_positives = Config::CLASSIFIER_FINAL_FALSE_POSITIVE_RATE;
    o.detection = Config::CLASSIFIER_FINAL_DETECTION_RATE;
    o.stage_false_positives = Config::CLASSIFIER_STAGE_MAX_FALSE_POSITIVE_RATE;
    o.stage_detection = Config::CLASSIFIER_STAGE_MIN_DETECTION_RATE;
    o.max_stages = Config::CLASSIFIER_MAX_STAGES;
    o.max_features = Config::CLASSIFIER_MAX_HYPOTHESIS_PER_STAGE;
    o.training_faces = Config::CLASSIFIER_FACES_TRAINING_SET_SIZE;
    o.validation_faces = Config::CLASSIFIER_FACES_VALIDATION_SET_SIZE;
    o.training_scenes = Config::CLASSIFIER_SCENES_TRAINING_SET_SIZE;
    o.validation_scenes = Config::CLASSIFIER_SCENES_VALIDATION_SET_SIZE;
    o.first_scenes = Config::CLASSIFIER_SCENES_CROPS_FIRST_CLASSIFIER;
    o.seed = Config::RANDOM_SEED;
    o.threads = Config::CUDA_CPU_THREADS;
    return o;
}

FolderImages::FolderImages(const std::string& training_faces, const std::string& validation_faces, const std::string& training_scenes, const std::string& validation_scenes, int n_training, int n_validation){
    getFiles(training_faces,n_training,_paths[TRAINING_FACES]);
    getFiles(validation_faces,n_validation,_paths[VALIDATION_FACES]);
    getAllFiles(training_scenes,_paths[TRAINING_SCENES]);
    getAllFiles(validation_scenes,_paths[VALIDATION_SCENES]);
}

Point FolderImages::size(Group group, int index){
    Point p;
    getSize(_paths[group][index].c_str(),&p);
    return p;
}

GreyImage FolderImages::load(Group group, int index){
    ulong** data;
    Point size;
    loadAsOriginalImage(&data,_paths[group][index].c_str(),&size);

    GreyImage image(size.x,size.y);
    for(ulong y=0;y<size.y;y++) for(ulong x=0;x<size.x;x++) image.pixels[y*size.x+x] = data[y][x];
    freeImgData(data,size);
    return image;
}

void ConsoleListener::started(int features){
    TrainingOptions o = configuredTraining();
    Logger::logger->log("INPUT INFO\n\n");
    Logger::logger->log("ARDIS_WIDTH: %d\nARDIS_HEIGHT: %d\n",(int) o.window.x,(int) o.window.y);
    Logger::logger->log("SHIFT_STEP: %d\nSTART_WIDTH: %d\nSTART_HEIGHT: %d\n",o.step,o.smallest_width,o.smallest_height);
    Logger::logger->log("FINAL_FALSE_POSITIVE_RATE: %f\nFINAL_DETECTION_RATE: %f\n",o.false_positives,o.detection);
    Logger::logger->log("STAGE_MAX_FALSE_POSITIVE_RATE: %f\nSTAGE_MIN_DETECTION_RATE: %f\n",o.stage_false_positives,o.stage_detection);
    Logger::logger->log("MAX_STAGES: %d\nMAX_FEATURES: %d\n",o.max_stages,o.max_features);
    Logger::logger->log("FACES: %d VALIDATION: %d\nSCENES: %d VALIDATION: %d FIRST STAGE: %d\nSEED: %d\n\n",o.training_faces,o.validation_faces,o.training_scenes,o.validation_scenes,o.first_scenes,o.seed);
    Logger::logger->log("Total Features: %d\n",features);
    printf("FACES FACTORY %d %d\n",features,features-1);
}

void ConsoleListener::stageStarted(int number){
    startClock();
}

void ConsoleListener::featureAdded(int stage, int features, const Hypothesy& h, double error, const StageRates& rates){
    Logger::debug->log("IT: %d-%d \n E_T: %.12f \n A_T %.12f \n",stage,features-1,error,h._alpha);
    Logger::debug->log("HYPOTHESY %lf %d %lf %d \n",h._threshold,(int) h._direction,h._alpha,(int) h._fm._id);
    Logger::debug->log("STAGE %d FEATURES %d AC: %.4f FP: %.4f DET: %.4f\n",stage,features,rates.ac,rates.fp,rates.detection);
}

void ConsoleListener::stageDone(const StageInfo& stage, const CascadeClassifier& cascade){
    stopClock("STAGE");

    std::ostringstream path;
    path << Config::STATES_PATH << "/classifier_" << stage.images << "_" << stage.number << "_" << stage.total_features;
    makeParentDirs(path.str());
    cascade.save(path.str());

    printf("STAGE %d: %d features, FP %.6f, DETECTION %.4f so far\n%s\n",stage.number,stage.features,stage.false_positives,stage.detection,path.str().c_str());
    fflush(stdout);
    Logger::debug->log("FINAL F: %.8f\nFINAL D: %.4f\n",stage.false_positives,stage.detection);
}

void ConsoleListener::searchingScenes(bool training, int have, int wanted, long looked){
    printf("BEFORE DIFF:: Scenes %d N %d TOTAL READ: %ld \n",have,wanted,looked);
}

void ConsoleListener::foundScenes(bool training, int have, int wanted, int found){
    printf("AFTER DIFF:: Total Crops %d Scenes %d N %d Diff %d \n",found,have,wanted,wanted-found);
}

void ConsoleListener::message(const std::string& text){
    printf("%s\n",text.c_str());
}
