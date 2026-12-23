#include "../headers/trainingImage.h"
#include "util/headers/detection.h"

#include <sstream>
#include <stdexcept>

TrainingImage::TrainingImage(std::string imagePath, ulong tt, bool has_buffer,int features_number):_img_path(imagePath),_tt(tt),_has_buffer(has_buffer),_features_number(features_number){
    _ii = loadIntegralImage(imagePath).release();
    if(_ii->_size.x!=Config::ARDIS_WIDTH || _ii->_size.y!=Config::ARDIS_HEIGHT){
        std::ostringstream msg;
        msg << imagePath << " is " << _ii->_size.x << "x" << _ii->_size.y << " but the cascade is trained with " << Config::ARDIS_WIDTH << "x" << Config::ARDIS_HEIGHT << " images (options -a and -b)";
        delete _ii;
        throw std::runtime_error(msg.str());
    }
    // printf("%s\n",imagePath.c_str());

    if(_has_buffer){   
        for(int i=0;i<features_number;i++){ 
          _ii_buffer.push_back( MAX_FEATURE_VALUE );  
        } 
    }
}

TrainingImage::TrainingImage(ulong** data, Point size, ulong tt):_tt(tt),_has_buffer(false){
    _ii = new IntegralImage(data,size);
}

double TrainingImage::filter(const FeatureMask& fm){
    //Check if CLASSIFIER_HAS_BUFFER and pick the value for this feature mask or compute the integral image
    if(_has_buffer){
        if(_ii_buffer[fm._id] == MAX_FEATURE_VALUE){
            _ii_buffer[fm._id] = _ii->filter(fm);        
        }           

        return _ii_buffer[fm._id];
    }else{
        return _ii->filter(fm);
    }    
    
}   

void TrainingImage::asPlainVector(PlainWriter<ulong>& pw, const TrainingImage& ti){
	pw.write(ti._tt);
	
	pw.write(ti._ii->_size.x);
	pw.write(ti._ii->_size.y);
	
	pw.writeArray(ti._ii->_data,ti._ii->_size.x,ti._ii->_size.y);	
}

TrainingImage* TrainingImage::fromPlainVector(PlainWriter<ulong>& pw){
	ulong tt = pw.read();
	Point size;
	
	size.x = pw.read();
	size.y = pw.read();
		
	ulong** data = pw.readArray(size.x,size.y);
	
	return new TrainingImage(data,size,tt);
}
