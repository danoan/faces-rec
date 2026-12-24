#include "util/headers/libutil.h"
#include "features/headers/libfeatures.h"

int main(int argc, char* argv[]){
    if(Config::readInput(argc,argv)!=1) return 1;
    
    TrainingOptions o = configuredTraining();
    FacesFeatureFactory fff(o.window,o.step,o.smallest_width,o.smallest_height);
    printf("FACES FACTORY %d %d\n",(int) fff._facesFeatures.size(),(int) fff._facesFeatures.size()-1);

    makeParentDirs(Config::PROJECT_PATH + "/output/features/");
    drawFeatureImage(fff._facesFeatures[Config::VIEWER_FEATURE_ID],0,Config::PROJECT_PATH + "/output/features/", Config::ARDIS_WIDTH);    
}