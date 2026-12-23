#include "../headers/trainer.h"

#include <algorithm>
#include <atomic>
#include <sstream>
#include <thread>

//The first stages see every window, so they have to be fast: they stop with few features, even if they let more scenes pass
static const int FIRST_STAGES = 5;
static const double FIRST_STAGES_MAX_FP_RATE = 0.7;

//A stage that lets this share of the scenes pass is not worth keeping
static const double USELESS_FP_RATE = 0.99;

void Trainer::inputInfo(){
    Logger::logger->log("INPUT INFO\n\n");
    Logger::logger->log("ARDIS_WIDTH: %d\nARDIS_HEIGHT: %d\n",_ardis.x,_ardis.y);
    Logger::logger->log("SHIFT_STEP: %d\nRESIZE_FACTOR: %f\nSTART_WIDTH: %d\nSTART_HEIGHT: %d\n",Config::CLASSIFIER_SHIFT_STEP,Config::CLASSIFIER_RESIZE_FACTOR,Config::CLASSIFIER_SUBWINDOW_START_WIDTH,Config::CLASSIFIER_SUBWINDOW_START_HEIGHT);
    Logger::logger->log("FINAL_FALSE_POSITIVE_RATE: %f\nFINAL_DETECTION_RATE: %f\n",_final_fp_rate,_final_det_rate);
    Logger::logger->log("STAGE_MAX_FALSE_POSITIVE_RATE: %f\nSTAGE_MIN_DETECTION_RATE: %f\n",_max_fp_rate,_min_det_rate);
    Logger::logger->log("MAX_STATES: %d\nBETA_MIN_VALUE: %f\n\n",Config::CLASSIFIER_MAX_STAGES, Config::CLASSIFIER_BETA_MIN_VALUE);

    Logger::logger->log("FEATURES INFO\n\n");
    Logger::logger->log("Total Features: %d\n",(int) _facesFactory._facesFeatures.size());
}

Trainer::Trainer(TrainerSetManager* tsm):_tsm(tsm),_stage_number(0),_fp_rate(1.0),_det_rate(1.0){
    _ardis.x = Config::ARDIS_WIDTH; _ardis.y = Config::ARDIS_HEIGHT;

    _final_fp_rate = Config::CLASSIFIER_FINAL_FALSE_POSITIVE_RATE;
    _final_det_rate = Config::CLASSIFIER_FINAL_DETECTION_RATE;

    _max_fp_rate = Config::CLASSIFIER_STAGE_MAX_FALSE_POSITIVE_RATE;
    _min_det_rate = Config::CLASSIFIER_STAGE_MIN_DETECTION_RATE;    

    _tsm->init(_facesFactory._facesFeatures.size(),Config::CLASSIFIER_INTEGRAL_IMAGE_BUFFER_SIZE);

    inputInfo();
}

Classifier Trainer::trainStage(double min_detection, StageRates& rates){
    bool first = _stage_number<FIRST_STAGES;
    int max_features = Config::CLASSIFIER_MAX_HYPOTHESIS_PER_STAGE;
    double max_fp = first ? std::max(FIRST_STAGES_MAX_FP_RATE,_max_fp_rate) : _max_fp_rate;

    _ct.initTable(_tsm->trs());
    _ct.sortImages(_facesFactory._facesFeatures,_tsm->trs(),std::max(1,Config::CUDA_CPU_THREADS));

    Classifier stage;
    while( (int) stage._hypothesis.size()<max_features && keepTraining(stage) ){
        rates = tuneStage(stage,_tsm->vas(),min_detection);
        Logger::debug->log("STAGE %d FEATURES %d AC: %.4f FP: %.4f DET: %.4f (MIN:%.4f)\n",_stage_number,(int) stage._hypothesis.size(),rates.ac,rates.fp,rates.detection,min_detection);

        if(rates.fp<=max_fp) break;
    }

    stage._ac = rates.ac;
    return stage;
}

CascadeClassifier Trainer::startTrainingCascade(){    
    CascadeClassifier cascade;
    int total_features = 0;

    while( _fp_rate>_final_fp_rate && _stage_number < Config::CLASSIFIER_MAX_STAGES ){
        if(_tsm->trs()._faces.empty() || _tsm->trs()._scenes.empty() || _tsm->vas()._faces.empty() || _tsm->vas()._scenes.empty()){
            printf("STOP: no more images to train or to validate with\n");
            break;
        }

        //The stages before may have used up part of the faces that the cascade is allowed to miss
        double min_detection = std::min(1.0, std::max(_min_det_rate,_final_det_rate/_det_rate));

        startClock();
        StageRates rates;
        Classifier stage = trainStage(min_detection,rates);
        stopClock("STAGE");
        fflush(stdout);

        if(stage._hypothesis.empty() || rates.fp>USELESS_FP_RATE){
            printf("STOP: stage %d cannot reject scenes while recognising %.4f of the faces\n",_stage_number,min_detection);
            break;
        }

        //With n scenes, a rate below 1/n cannot be told from zero
        _fp_rate *= std::max(rates.fp, 1.0/_tsm->vas()._scenes.size());
        _det_rate *= rates.detection;

        cascade.addClassifier(stage);
        total_features += stage._hypothesis.size();

        std::ostringstream path;
        path << Config::STATES_PATH << "/classifier_" << _tsm->trs()._faces.size()+_tsm->trs()._scenes.size() << "_" << _stage_number << "_" << total_features;
        makeParentDirs(path.str());
        cascade.save(path.str());

        printf("STAGE %d: %d features, FP %.6f, DETECTION %.4f so far\n%s\n",_stage_number,(int) stage._hypothesis.size(),_fp_rate,_det_rate,path.str().c_str());
        Logger::debug->log("FINAL F: %.8f\nFINAL D: %.4f\n",_fp_rate,_det_rate);

        _stage_number++;
        if(_tsm->resetSets(_stage_number,cascade)==-1) break;
    }

    printf("CASCADE: %d stages, %d features. On the validation set: FP %g (wanted %g), DETECTION %.4f (wanted %.4f)\n",(int) cascade._classifiers.size(),total_features,_fp_rate,_final_fp_rate,_det_rate,_final_det_rate);
    return cascade;
}

bool Trainer::keepTraining(Classifier& cl){
    const std::vector<FeatureMask>& features = _facesFactory._facesFeatures;
    const int CHUNK = 64;

    int nthreads = std::max(1,Config::CUDA_CPU_THREADS);
    std::vector<TableItem> best(nthreads,TableItem(0,0,FACE,1.0,1));
    std::vector<int> best_feature(nthreads,-1);
    std::atomic<int> next(0);

    std::vector<std::thread> threads;
    for(int t=0;t<nthreads;t++){
        threads.push_back( std::thread([&,t](){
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
        }) );
    }
    for(int t=0;t<nthreads;t++) threads[t].join();

    int b=0;
    for(int t=1;t<nthreads;t++){
        //On a tie the first feature wins, so that the result does not depend on the threads
        if( best[t]._error<best[b]._error || (best[t]._error==best[b]._error && best_feature[t]<best_feature[b]) ) b=t;
    }

    double e_t = best[b]._error;
    if(best_feature[b]<0 || e_t>=0.5-1e-9) return false;

    //Without the minimum, a feature without errors would set every weight to zero
    double b_t = std::max(e_t/(1-e_t), Config::CLASSIFIER_BETA_MIN_VALUE);
    double a_t = log(1.0/b_t);

    Hypothesy h(best[b]._filter_value, best[b]._direction, a_t, features[best_feature[b]]);
    Logger::debug->log("IT: %d-%d \n E_T: %.12f \n B_T: %.12f \n A_T %.12f \n",_stage_number,(int) cl._hypothesis.size(),e_t,b_t,a_t);
    Logger::debug->log("HYPOTHESY %lf %d %lf %d \n",h._threshold,(int) h._direction,h._alpha,(int) h._fm._id);

    cl.addHypothesy(h);
    cl._ardis = _ardis;

    _ct.updateWeights(b_t,h,_tsm->trs());
    return true;
}
