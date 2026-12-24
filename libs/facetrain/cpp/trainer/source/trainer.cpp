#include "../headers/trainer.h"

#include <algorithm>
#include <atomic>
#include <sstream>

#include "../headers/parallel.h"

//The first stages see every window, so they have to be fast: they stop with few features, even if they let more scenes pass
static const int FIRST_STAGES = 5;
static const double FIRST_STAGES_MAX_FP_RATE = 0.7;

//A stage that lets this share of the scenes pass is not worth keeping
static const double USELESS_FP_RATE = 0.99;

//Without a minimum, a feature without errors would set every weight to zero
static const double MIN_BETA = 1e-8;

static TrainingListener nobody;

//Before the features are made, as bad options would make the program run out of memory
static const TrainingOptions& checked(const TrainingOptions& options){
    options.check();
    return options;
}

Trainer::Trainer(TrainerSetManager* tsm, const TrainingOptions& options, TrainingListener* listener):_options(checked(options)),_listener(listener==NULL?&nobody:listener),
    _stage_number(0),_reason(MAX_STAGES),_facesFactory(options.window,options.step,options.smallest_width,options.smallest_height),_tsm(tsm),_fp_rate(1.0),_det_rate(1.0){
    _listener->started(_facesFactory._facesFeatures.size());
    _tsm->init();
}

Classifier Trainer::trainStage(double min_detection, StageRates& rates){
    bool first = _stage_number<FIRST_STAGES;
    double max_fp = first ? std::max(FIRST_STAGES_MAX_FP_RATE,_options.stage_false_positives) : _options.stage_false_positives;

    _listener->stageStarted(_stage_number);
    _ct.initTable(_tsm->trs());
    if(!_ct.sortImages(_facesFactory._facesFeatures,_tsm->trs(),_options.threads,[this](){return _listener->cancelled();})){
        std::ostringstream msg;
        msg << _tsm->trs().size() << " images x " << _facesFactory._facesFeatures.size() << " features do not fit in memory: training will be slow";
        _listener->message(msg.str());
    }

    Classifier stage;
    double error;
    while( (int) stage._hypothesis.size()<_options.max_features && !_listener->cancelled() && keepTraining(stage,&error) ){
        rates = tuneStage(stage,_tsm->vas(),min_detection);
        _listener->featureAdded(_stage_number,stage._hypothesis.size(),stage._hypothesis.back(),error,rates);

        if(rates.fp<=max_fp) break;
    }

    stage._ac = rates.ac;
    return stage;
}

CascadeClassifier Trainer::startTrainingCascade(){
    CascadeClassifier cascade;
    int total_features = 0;

    while(true){
        if(_listener->cancelled()){ _reason = CANCELLED; break; }
        if(_fp_rate<=_options.false_positives){ _reason = REACHED; break; }
        if(_stage_number>=_options.max_stages){ _reason = MAX_STAGES; break; }

        if(_tsm->trs()._faces.empty() || _tsm->trs()._scenes.empty() || _tsm->vas()._faces.empty() || _tsm->vas()._scenes.empty()){
            _listener->message("STOP: no more images to train or to validate with");
            _reason = NO_IMAGES;
            break;
        }

        //The stages before may have used up part of the faces that the cascade is allowed to miss
        double min_detection = std::min(1.0, std::max(_options.stage_detection,_options.detection/_det_rate));

        StageRates rates;
        Classifier stage = trainStage(min_detection,rates);
        if(_listener->cancelled()){ _reason = CANCELLED; break; }      //The stage may not be complete

        if(stage._hypothesis.empty() || rates.fp>USELESS_FP_RATE){
            std::ostringstream msg;
            msg << "STOP: stage " << _stage_number << " cannot reject scenes while recognising " << min_detection << " of the faces";
            _listener->message(msg.str());
            _reason = NO_IMPROVEMENT;
            break;
        }

        //With n scenes, a rate below 1/n cannot be told from zero
        _fp_rate *= std::max(rates.fp, 1.0/_tsm->vas()._scenes.size());
        _det_rate *= rates.detection;

        cascade.addClassifier(stage);
        total_features += stage._hypothesis.size();

        StageInfo info = {_stage_number,(int) stage._hypothesis.size(),total_features,_tsm->trs().size(),_fp_rate,_det_rate};
        _listener->stageDone(info,cascade);

        _stage_number++;
        if(_fp_rate<=_options.false_positives || _stage_number>=_options.max_stages) continue;     //Harder scenes would not be used
        if(_tsm->resetSets(_stage_number,cascade)==-1){ _reason = NO_IMAGES; break; }
    }

    return cascade;
}

bool Trainer::keepTraining(Classifier& cl, double* error){
    const std::vector<FeatureMask>& features = _facesFactory._facesFeatures;
    const int CHUNK = 64;

    int nthreads = std::max(1,_options.threads);
    std::vector<TableItem> best(nthreads);
    std::vector<int> best_feature(nthreads,-1);
    std::atomic<int> next(0);

    inParallel(nthreads,[&](int t){
        std::vector<ClassificationTable::Row> rows;
        for(int from=next.fetch_add(CHUNK); from<(int) features.size(); from=next.fetch_add(CHUNK)){
            int to = std::min(from+CHUNK,(int) features.size());
            for(int i=from;i<to;i++){
                TableItem item = _ct.sorted() ? _ct.getBestTableItem(i,features[i],_tsm->trs()) : _ct.getBestTableItem(features[i],_tsm->trs(),rows);
                if(item._error<best[t]._error){
                    best[t] = item;
                    best_feature[t] = i;
                }
            }
        }
    });

    int b=0;
    for(int t=1;t<nthreads;t++){
        //On a tie the first feature wins, so that the result does not depend on the threads
        if( best[t]._error<best[b]._error || (best[t]._error==best[b]._error && best_feature[t]<best_feature[b]) ) b=t;
    }

    double e_t = best[b]._error;
    if(best_feature[b]<0 || e_t>=0.5-1e-9) return false;

    double b_t = std::max(e_t/(1-e_t), MIN_BETA);
    double a_t = log(1.0/b_t);

    Hypothesy h(best[b]._filter_value, best[b]._direction, a_t, features[best_feature[b]]);
    cl.addHypothesy(h);
    cl._ardis = _options.window;

    _ct.updateWeights(b_t,h,_tsm->trs());
    if(error!=NULL) *error = e_t;
    return true;
}
