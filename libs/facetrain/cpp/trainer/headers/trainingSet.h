#ifndef __TRAINING_SET__
#define __TRAINING_SET__

#include <vector>
#include "trainingImage.h"
#include "trainingImageDescriptor.h"
#include "classifier/headers/classifier.h"

class TrainingSet{
private:
    TrainingSet(const TrainingSet&);            //Not copyable: it owns the images
    TrainingSet& operator=(const TrainingSet&);
public:
    TrainingSet(){};
    ~TrainingSet(){clear();};

    std::vector<TrainingImage*> _faces;
    std::vector<TrainingImage*> _scenes;

    void addFace(const GreyImage& image);

    /*The crops that tid has now*/
    void addScenes(const TID& tid);

    /*Deletes the images that the classifier does not take for faces*/
    static void keepAccepted(std::vector<TrainingImage*>& images, ClassifierInterface& cc);

    inline TrainingImage* get(int index){
        if(index<(int) _faces.size()){
            return _faces[index];
        }else{
            return _scenes[ index- _faces.size() ];
        }
    };
    inline int size(){ return _faces.size() + _scenes.size(); };

    void clearScenes(){ for(int i=_scenes.size()-1;i>=0;i--) delete _scenes[i]; _scenes.clear(); };
    void clearFaces(){ for(int i=_faces.size()-1;i>=0;i--) delete _faces[i]; _faces.clear(); };
    void clear(){clearScenes();clearFaces();};
};

#endif
