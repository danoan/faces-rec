#include "../headers/trainingSet.h"

void TrainingSet::addFace(const GreyImage& image){
    _faces.push_back(new TrainingImage(image.pixels.data(),image.width,image.height,FACE));
}

void TrainingSet::addScenes(const TID& tid){
    std::list<ulong**>::const_iterator it;
    for(it=tid._crops.begin();it!=tid._crops.end();it++) _scenes.push_back(new TrainingImage(*it,tid._crop_size,SCENE));
}

void TrainingSet::keepAccepted(std::vector<TrainingImage*>& images, ClassifierInterface& cc){
    std::vector<TrainingImage*> kept;
    for(size_t i=0;i<images.size();i++){
        if( cc.isFace(*(images[i]->_ii))==1 ) kept.push_back(images[i]);
        else delete images[i];
    }
    images.swap(kept);
}
