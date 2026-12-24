#include "../headers/facesFeatureFactory.h"

FacesFeatureFactory::FacesFeatureFactory(Point window, int step, int width, int height){
    FMF factories[5];

    factories[0] = MaskTwoHorizontalFactory(window,step,step,1,width,height);
    factories[1] = MaskTwoVerticalFactory(window,step,step,1,width,height);
    factories[2] = MaskThreeHorizontalFactory(window,step,step,1,width,height);
    factories[3] = MaskThreeVerticalFactory(window,step,step,1,width,height);
    factories[4] = MaskDiagonalFactory(window,step,step,1,width,height);

    int counter=0;
    for(int i=0;i<5;i++){
        while( factories[i].hasNext()==1 ){
            _facesFeatures.push_back( factories[i].next(counter++) );
        }        
    }

    _nextIndex=0;
    _size=_facesFeatures.size();
}

FeatureMask FacesFeatureFactory::next(){
    return _facesFeatures[_nextIndex++];
}

int FacesFeatureFactory::hasNext(){
    int r = _nextIndex>=_size?-1:1;    
    if(r==-1){
        _nextIndex=0;   //Automatic Restart
    }
    return r;
}
