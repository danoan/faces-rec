#ifndef __TRAINING__
#define __TRAINING__

#include <string>
#include <vector>

#include "trainer/headers/imageSource.h"
#include "trainer/headers/trainingListener.h"
#include "trainer/headers/trainingOptions.h"

/*What the command line asked for*/
TrainingOptions configuredTraining();

/*The images of four folders, read with ImageMagick*/
class FolderImages:public ImageSource{
private:
    std::vector<std::string> _paths[4];
public:
    /*At most n_training and n_validation faces are listed. The scenes, all of them*/
    FolderImages(const std::string& training_faces, const std::string& validation_faces, const std::string& training_scenes, const std::string& validation_scenes, int n_training, int n_validation);

    int count(Group group){return _paths[group].size();};
    Point size(Group group, int index);
    GreyImage load(Group group, int index);
    std::string name(Group group, int index){return _paths[group][index];};
};

/*Prints what happens, writes the logs, and saves the cascade in STATES_PATH after each stage. Needs Logger::init*/
class ConsoleListener:public TrainingListener{
public:
    void started(int features);
    void stageStarted(int number);
    void featureAdded(int stage, int features, const Hypothesy& h, double error, const StageRates& rates);
    void stageDone(const StageInfo& stage, const CascadeClassifier& cascade);
    void searchingScenes(bool training, int have, int wanted, long looked);
    void foundScenes(bool training, int have, int wanted, int found);
    void message(const std::string& text);
};

#endif
