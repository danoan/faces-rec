#include "util/headers/libutil.h"
#include "features/headers/libfeatures.h"

int main(int argc, char* argv[]){
    if(Config::readInput(argc,argv)!=1) return 1;
    
    FacesFeatureFactory fff;
    FeatureMask fm;
    fm = fff.next();

    makeParentDirs(Config::PROJECT_PATH + "/output/features/");
    drawFeatureImage(fff._facesFeatures[Config::VIEWER_FEATURE_ID],0,Config::PROJECT_PATH + "/output/features/", Config::ARDIS_WIDTH);    
}