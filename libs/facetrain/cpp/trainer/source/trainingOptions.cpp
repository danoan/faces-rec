#include "../headers/trainingOptions.h"

#include <stdexcept>

TrainingOptions::TrainingOptions():step(2),smallest_width(4),smallest_height(4),
    false_positives(1e-6),detection(0.9),stage_false_positives(0.5),stage_detection(0.995),max_stages(25),max_features(200),
    training_faces(5000),validation_faces(1300),training_scenes(5000),validation_scenes(5000),first_scenes(5000),
    seed(-1),threads(1){
    window.x = window.y = 24;
}

static void need(bool ok, const char* what){
    if(!ok) throw std::invalid_argument(what);
}

static bool isShare(double v){
    return v>0 && v<=1;
}

void TrainingOptions::check() const{
    need(window.x>=6 && window.y>=6 && window.x<=1000 && window.y<=1000,"The faces have to be from 6 to 1000 pixels wide and high");
    need(step>=1,"The step between features has to be at least 1");

    //The features are made of 2 or 3 parts, so the smallest one is rounded up
    need(smallest_width>=1 && smallest_height>=1,"The smallest feature has to have at least 1 pixel");
    need((smallest_width+2)/3*3<=(int) window.x && (smallest_width+1)/2*2<=(int) window.x &&
         (smallest_height+2)/3*3<=(int) window.y && (smallest_height+1)/2*2<=(int) window.y,"The smallest feature does not fit in the faces");

    need(isShare(detection) && isShare(stage_detection),"The detection rates have to be above 0, and at most 1");
    need(false_positives>=0 && false_positives<=1 && isShare(stage_false_positives),"The false positive rates have to be from 0 to 1");
    need(max_stages>=1 && max_features>=1,"At least one stage and one feature are needed");
    need(training_faces>=1 && validation_faces>=1 && training_scenes>=1 && validation_scenes>=1 && first_scenes>=1,"At least one image of each type is needed");
}
