#include "../headers/trainingImageDescriptor.h"

#include <stdexcept>

int TID::prime_numbers[146] = {83,89,97,101,103,107,109,113,127,131,137,139,149,151,157,163,167,173,179,181,191,193,197,199,211,223,227,229,233,239,241,251,257,263,269,271,277,281,283,293,307,311,313,317,331,337,347,349,353,359,367,373,379,383,389,397,401,409,419,421,431,433,439,443,449,457,461,463,467,479,487,491,499,503,509,521,523,541,547,557,563,569,571,577,587,593,599,601,607,613,617,619,631,641,643,647,653,659,661,673,677,683,691,701,709,719,727,733,739,743,751,757,761,769,773,787,797,809,811,821,823,827,829,839,853,857,859,863,877,881,883,887,907,911,919,929,937,941,947,953,967,971,977,983,991,997};

/*How many different crops an image has*/
static int countCrops(int width, int height, Point crop, int shift_step){
    if(width<(int) crop.x || height<(int) crop.y) return 0;
    return ((width-(int) crop.x)/shift_step+1) * ((height-(int) crop.y)/shift_step+1);
}

static void freeCrop(ulong** crop, Point size){
    for(ulong i=0;i<size.y;i++) free(crop[i]);
    free(crop);
}

TID::TID(ImageSource* source, ImageSource::Group group, int index, Point original_size, double scale, Point crop_size):_ii(NULL),_source(source),_group(group),_index(index),_scale(scale),_crop_size(crop_size){
    _shift_step=1;

    _max_crops = countCrops((int) (original_size.x/scale),(int) (original_size.y/scale),_crop_size,_shift_step);
    if(_max_crops==0) throw std::invalid_argument(source->name(group,index) + " is smaller than the faces");

    //rand, and not a generator of its own: with the same seed, a training gives the same cascade as it always did
    _last_crop = rand()%_max_crops;
    _random_hop = choose_random_hop(_max_crops);
    _crops_read = 0;
}

int TID::choose_random_hop(int total_crops){
    //A hop that does not divide the total goes through every crop before repeating one
    for(int i=0;i<146;i++){
        if(total_crops%TID::prime_numbers[i]!=0){
            return TID::prime_numbers[i];
        }
    }
    return 1;
}

void TID::freeCrops(){
    std::list<ulong**>::iterator it;
    for(it=_crops.begin();it!=_crops.end();it++) freeCrop(*it,_crop_size);
    _crops.clear();
}

void TID::release(){
    freeCrops();
    delete _ii;
    _ii=NULL;
}

int TID::loadNextCrops(int n, int& totalRead, int& theEnd, const ClassifierInterface* cc){
    freeCrops();
    totalRead=0;

    theEnd = _crops_read>=_max_crops ? 1 : 0;
    if(theEnd==1){
        release();
        return 0;
    }

    if(_ii==NULL){
        GreyImage image = shrink(_source->load(_group,_index),_scale);
        _ii = new IntegralImage(image.pixels.data(),image.width,image.height);
    }

    int columns = (_ii->_size.x-_crop_size.x)/_shift_step + 1;
    while(_crops.size()<n && _crops_read<_max_crops){
        int x = (_last_crop%columns)*_shift_step;
        int y = (_last_crop/columns)*_shift_step;
        _last_crop = (_last_crop+_random_hop)%_max_crops;
        _crops_read++;
        totalRead++;

        if(cc!=NULL && cc->isFace(*_ii,Subwindow(x,y,_crop_size,1,0))!=1) continue;

        ulong** crop = (ulong**) malloc(sizeof(ulong*)*_crop_size.y);
        for(int h=0;h<_crop_size.y;h++){
            crop[h] = (ulong*) malloc(sizeof(ulong)*_crop_size.x);
            for(int w=0;w<_crop_size.x;w++) crop[h][w] = _ii->sum(x,y,w+1,h+1);
        }
        _crops.push_back(crop);
    }

    return _crops.size();
}
