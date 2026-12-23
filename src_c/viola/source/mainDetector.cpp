#include <stdexcept>
#include <vector>
#include <string>

#include "../../util/headers/libutil.h"
#include "../../feature/headers/libfeature.h"
#include "../../classifier/headers/libclassifier.h"
#include "../../detector/headers/libdetector.h"

/*The cascade knows the size of the images it was trained with*/
CascadeClassifier loadCascade(std::string path){
    CascadeClassifier cc;
    cc.load(path);

    Point ardis = cc._classifiers[0].ardis();
    Config::ARDIS_WIDTH = ardis.x;
    Config::ARDIS_HEIGHT = ardis.y;
    return cc;
}

/*Each image of the folder is a single window*/
void detectSimpleFaces(std::string img_dir, std::string classifier_path){
    CascadeClassifier cc = loadCascade(classifier_path);

    std::vector<std::string> files;
    getAllFiles(img_dir,files);

    int faces_count=0;
    for(size_t i=0;i<files.size();i++){
        IntegralImage ii(files[i]);
        faces_count+= cc.isFace(ii);
    }

    printf("FACES DETECTED %d/%d\n",faces_count,(int) files.size());
}

void detectFaces(std::string img_path, std::string classifier_path){
    CascadeClassifier cc = loadCascade(classifier_path);
    IntegralImage ii(img_path);

    Detector d(Config::DETECTOR_GENERATIONS,cc._classifiers[0].ardis(),Config::DETECTOR_SHIFT_STEP,Config::DETECTOR_MIN_FACE,Config::DETECTOR_OVERLAP);

    startClock();
    std::vector<Detection> faces = d.detect(cc,ii);
    stopClock("Detection Time");

    printf("FACES: %d\n",(int) faces.size());
    for(size_t i=0;i<faces.size();i++){
        printf("x %d y %d w %d h %d score %.4f windows %d\n",faces[i].x,faces[i].y,faces[i].w,faces[i].h,faces[i].score,faces[i].merged);
    }

    if(Config::DETECTOR_DRAW==1 || Config::DETECTOR_DISPLAY){
        std::string save_path;
        if(Config::DETECTOR_DRAW==1){
            save_path = Config::PROJECT_PATH + "/analysis/detector_output/img_det.pgm";
            makeParentDirs(save_path);
        }
        drawDetections(img_path,faces,save_path,Config::DETECTOR_DISPLAY);
    }
}

int main(int argc, char* argv[]){
    try{
        if( Config::readInput(argc,argv)!= 1) return 1;

        std::string classifier_path = Config::CLASSIFIERS_PATH + "/" + Config::DETECTOR_CLASSIFIER_PATH;
        if(Config::DETECTOR_DETECT_FACES){
            detectFaces(Config::DATASET_PATH + Config::DETECTOR_IMG_PATH, classifier_path);
        }else if(Config::DETECTOR_SIMPLE_FACES){
            detectSimpleFaces(Config::DETECTOR_IMG_DIR, classifier_path);
        }
    }catch(const std::exception& e){
        fprintf(stderr,"%s\n",e.what());
        return 1;
    }
    return 0;
}
