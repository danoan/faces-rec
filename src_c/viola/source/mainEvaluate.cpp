/*
Measures a cascade on labelled images:

    evaluate.out [options of detector.out] cascade labels.txt

Each line of labels.txt is an image (relative to the folder of labels.txt) and one of its faces:
image x1 y1 x2 y2. An image with more faces takes more lines, and one without faces has only its name.
A face is found if a detection has an overlap (intersection over union) of at least 0.5 with it.
*/
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <unistd.h>

#include "../../util/headers/libutil.h"
#include "../../classifier/headers/libclassifier.h"
#include "../../detector/headers/libdetector.h"

static const double MIN_OVERLAP = 0.5;

int main(int argc, char* argv[]){
    try{
        if( Config::readInput(argc,argv)!=1) return 1;
        if(argc-optind!=2){
            fprintf(stderr,"usage: %s [options] cascade labels.txt\n",argv[0]);
            return 1;
        }

        CascadeClassifier cc;
        cc.load(argv[optind]);

        std::string labels_path = argv[optind+1];
        std::string folder = labels_path.find('/')==std::string::npos ? "." : labels_path.substr(0,labels_path.rfind('/'));
        std::ifstream labels(labels_path.c_str());
        if(!labels) throw std::runtime_error("Labels could not be opened: " + labels_path);

        std::map<std::string,std::vector<Detection> > images;
        std::string line;
        while(std::getline(labels,line)){
            std::istringstream is(line);
            std::string name;
            if(!(is >> name) || name[0]=='#') continue;

            std::vector<Detection>& faces = images[name];
            int x1,y1,x2,y2;
            if(is >> x1 >> y1 >> x2 >> y2){
                Detection d = {x1,y1,x2-x1,y2-y1,0,0};
                faces.push_back(d);
            }
        }
        if(images.empty()) throw std::runtime_error("No image in " + labels_path);

        Detector detector(Config::DETECTOR_GENERATIONS,cc._classifiers[0].ardis(),Config::DETECTOR_SHIFT_STEP,Config::DETECTOR_MIN_FACE,Config::DETECTOR_OVERLAP);

        int total_faces=0, total_found=0, total_false=0;
        std::map<std::string,std::vector<Detection> >::iterator it;
        for(it=images.begin();it!=images.end();it++){
            IntegralImage ii(folder + "/" + it->first);
            std::vector<Detection> detections = detector.detect(cc,ii);

            std::vector<bool> used(it->second.size(),false);
            int found=0;
            for(size_t d=0;d<detections.size();d++){
                for(size_t f=0;f<used.size();f++){
                    if(!used[f] && overlap(detections[d],it->second[f])>=MIN_OVERLAP){
                        used[f]=true;
                        found++;
                        break;
                    }
                }
            }

            int false_positives = detections.size()-found;
            printf("%s: %d/%d faces, %d false positives\n",it->first.c_str(),found,(int) used.size(),false_positives);
            total_faces += used.size();
            total_found += found;
            total_false += false_positives;
        }

        printf("DETECTION RATE: %.4f (%d/%d)\nFALSE POSITIVES PER IMAGE: %.2f\n",total_faces>0?1.0*total_found/total_faces:0,total_found,total_faces,1.0*total_false/images.size());
    }catch(const std::exception& e){
        fprintf(stderr,"%s\n",e.what());
        return 1;
    }
    return 0;
}
