#ifndef __TRAINING_OPTIONS__
#define __TRAINING_OPTIONS__

#include "base/headers/basic.h"

struct TrainingOptions{
    Point window;                   //Size of the faces

    int step;                       //Pixels between a feature and the next
    int smallest_width;             //Of the features
    int smallest_height;

    double false_positives;         //Wanted of the whole cascade
    double detection;
    double stage_false_positives;   //Wanted of each stage
    double stage_detection;
    int max_stages;
    int max_features;               //In each stage

    int training_faces;
    int validation_faces;
    int training_scenes;
    int validation_scenes;
    int first_scenes;               //To train the first stage

    int seed;                       //-1: from the clock
    int threads;                    //They change the speed, and not the result

    TrainingOptions();

    /*Throws std::invalid_argument if the training could not work with them*/
    void check() const;
};

#endif
