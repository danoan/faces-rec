#include "../headers/stageRates.h"

#include <algorithm>
#include <cmath>
#include <functional>

static std::vector<double> allVotes(const Classifier& stage, const std::vector<TrainingImage*>& images){
    std::vector<double> votes;
    for(size_t i=0;i<images.size();i++) votes.push_back( stage.votes(*(images[i]->_ii),Subwindow(0,0,images[i]->_ii->_size,1,1)) );
    return votes;
}

static double shareAbove(const std::vector<double>& votes, double ac){
    if(votes.empty()) return 0;
    return 1.0*std::count_if(votes.begin(),votes.end(),[ac](double v){return v>=ac;})/votes.size();
}

StageRates tuneStage(const Classifier& stage, TrainingSet& validation, double min_detection){
    StageRates rates;
    std::vector<double> faces = allVotes(stage,validation._faces);
    std::vector<double> scenes = allVotes(stage,validation._scenes);

    if(!faces.empty()){
        std::sort(faces.begin(),faces.end(),std::greater<double>());
        int needed = (int) ceil(min_detection*faces.size() - 1e-9);
        needed = std::max(1,std::min(needed,(int) faces.size()));

        rates.ac = std::max(0.0, faces[needed-1] - 1e-9);   //The margin is for rounding
    }

    rates.detection = shareAbove(faces,rates.ac);
    rates.fp = shareAbove(scenes,rates.ac);
    return rates;
}
