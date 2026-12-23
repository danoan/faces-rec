#include "../headers/trainingImageDescriptor.h"

int TID::prime_numbers[146] = {83,89,97,101,103,107,109,113,127,131,137,139,149,151,157,163,167,173,179,181,191,193,197,199,211,223,227,229,233,239,241,251,257,263,269,271,277,281,283,293,307,311,313,317,331,337,347,349,353,359,367,373,379,383,389,397,401,409,419,421,431,433,439,443,449,457,461,463,467,479,487,491,499,503,509,521,523,541,547,557,563,569,571,577,587,593,599,601,607,613,617,619,631,641,643,647,653,659,661,673,677,683,691,701,709,719,727,733,739,743,751,757,761,769,773,787,797,809,811,821,823,827,829,839,853,857,859,863,877,881,883,887,907,911,919,929,937,941,947,953,967,971,977,983,991,997};

TID::TID(std::string img_path): _img_data(NULL), _img_path(img_path), _crop_selector(false){}

TID::TID(std::string img_path, Point original_size, double scale): _img_data(NULL), _img_path(img_path), _scale(scale), _crop_selector(true){
    _crop_size.x = Config::ARDIS_WIDTH;
    _crop_size.y = Config::ARDIS_HEIGHT;
    _shift_step=1;

    Point size;
    size.x = (ulong) (original_size.x/scale);
    size.y = (ulong) (original_size.y/scale);
    _max_crops = countCrops(size,_crop_size.x,_crop_size.y,_shift_step);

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
    for(it=_crops.begin();it!=_crops.end();it++) freeImgData(*it,_crop_size);
    _crops.clear();
}

void TID::release(){
    freeCrops();
    if(_img_data!=NULL) freeImgData(_img_data,_img_size);
    _img_data=NULL;
}

int TID::loadNextCrops(int n, int& totalRead, int& theEnd, int(* checkData)(ulong**,Point,void*), void* vp){
    ulong*** data;

    freeCrops();

    if(_crops_read>=_max_crops){
        theEnd=1;
        release();
        totalRead=0;
        return 0;
    }
    else theEnd=0;    

    if(_img_data==NULL){
        loadAsOriginalImage(&_img_data,_img_path.c_str(),&_img_size);
        shrinkImage(&_img_data,&_img_size,_scale);
    }

    totalRead = _crops_read;
    int total_crops = getImageCrops(&data,&_img_data,&_img_size,&_last_crop,&_crops_read,n,_max_crops,_crop_size.x,_crop_size.y,_shift_step,_random_hop,checkData,vp,0);

    for(int i=0;i<total_crops;i++){
        _crops.push_back(data[i]);
    }
    free(data);

    totalRead = _crops_read - totalRead;

    return total_crops;
}
