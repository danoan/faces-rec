#include "facetrain.h"

#include <cstdio>
#include <sstream>
#include <stdexcept>

#include "trainer/headers/libtrainer.h"

class CallerImages:public ImageSource{
private:
	const int* _counts;
	const int* const* _sizes;
	const ft_callbacks* _callbacks;
public:
	CallerImages(const int* counts, const int* const* sizes, const ft_callbacks* callbacks):_counts(counts),_sizes(sizes),_callbacks(callbacks){};

	int count(Group group){return _counts[group];};

	Point size(Group group, int index){
		Point p;
		p.x = _sizes[group][2*index];
		p.y = _sizes[group][2*index+1];
		return p;
	};

	GreyImage load(Group group, int index){
		Point p = size(group,index);
		GreyImage image(p.x,p.y);
		if(!_callbacks->load(_callbacks->user,group,index,image.pixels.data(),image.width,image.height)) throw std::runtime_error("Could not read the " + name(group,index));
		return image;
	};
};

class CallerListener:public TrainingListener{
private:
	const ft_callbacks* _c;
public:
	CallerListener(const ft_callbacks* callbacks):_c(callbacks){};

	bool cancelled(){return _c->cancelled!=NULL && _c->cancelled(_c->user)!=0;};
	void started(int features){if(_c->started!=NULL) _c->started(_c->user,features);};
	void featureAdded(int stage, int features, const Hypothesy& h, double error, const StageRates& rates){
		if(_c->feature!=NULL) _c->feature(_c->user,stage,features,rates.fp,rates.detection);
	};
	void stageDone(const StageInfo& s, const CascadeClassifier& cascade){
		if(_c->stage==NULL) return;
		std::ostringstream text;
		cascade.write(text);
		ft_stage stage = {s.number,s.features,s.total_features,s.images,s.false_positives,s.detection};
		_c->stage(_c->user,&stage,text.str().c_str());
	};
	void searchingScenes(bool training, int have, int wanted, long looked){if(_c->searching!=NULL) _c->searching(_c->user,training,have,wanted);};
	void message(const std::string& text){if(_c->message!=NULL) _c->message(_c->user,text.c_str());};
};

static int reason(Trainer::Reason r){
	switch(r){
		case Trainer::REACHED: return FT_REACHED;
		case Trainer::NO_IMPROVEMENT: return FT_NO_IMPROVEMENT;
		case Trainer::NO_IMAGES: return FT_NO_IMAGES;
		case Trainer::CANCELLED: return FT_CANCELLED;
		default: return FT_MAX_STAGES;
	}
}

int ft_train(const ft_options* o, const int counts[FT_GROUPS], const int* const sizes[FT_GROUPS], const ft_callbacks* callbacks, char* error, int error_size){
	//Exceptions cannot leave a C function
	try{
		if(o==NULL || counts==NULL || sizes==NULL || callbacks==NULL || callbacks->load==NULL) throw std::invalid_argument("The options, the images and the function that loads them are needed");
		for(int g=0;g<FT_GROUPS;g++){
			if(counts[g]<1 || sizes[g]==NULL) throw std::invalid_argument("There is no image in one of the four groups");
			for(int i=0;i<2*counts[g];i++) if(sizes[g][i]<1) throw std::invalid_argument("An image is empty");
		}

		TrainingOptions options;
		options.window.x = options.window.y = o->window<0 ? 0 : o->window;
		options.step = o->step;
		options.smallest_width = options.smallest_height = o->smallest_feature;
		options.false_positives = o->false_positives;
		options.detection = o->detection;
		options.stage_false_positives = o->stage_false_positives;
		options.stage_detection = o->stage_detection;
		options.max_stages = o->stages;
		options.max_features = o->stage_features;
		options.training_faces = o->faces;
		options.validation_faces = o->validation_faces;
		options.training_scenes = o->scenes;
		options.validation_scenes = o->validation_scenes;
		options.first_scenes = o->first_scenes;
		options.seed = o->seed;
		options.threads = o->threads;

		CallerImages images(counts,sizes,callbacks);
		CallerListener listener(callbacks);
		TrainerSetCrop sets(&images,options,&listener);
		Trainer trainer(&sets,options,&listener);
		trainer.startTrainingCascade();
		return reason(trainer.reason());
	}catch(const std::exception& e){
		if(error!=NULL && error_size>0) snprintf(error,error_size,"%s",e.what());
		return FT_ERROR;
	}
}
