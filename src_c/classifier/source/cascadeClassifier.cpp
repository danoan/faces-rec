#include "../headers/cascadeClassifier.h"

#include <iomanip>
#include <stdexcept>

static const std::string FILE_VERSION = "faces-rec-cascade-2";

bool CascadeClassifier::evaluate(const IntegralImage &ii, const Subwindow &sw, double ac, double* score) const{
    double total=0;
    for(size_t i=0;i<_classifiers.size();i++){
        if( !_classifiers[i].evaluate(ii,sw,ac,score) ){
            return false;
        }
        total+=*score;
    }

    *score = _classifiers.empty() ? 0 : total/_classifiers.size();
    return true;
}

void CascadeClassifier::resize(double factor){
    for(int i=0;i<_classifiers.size();i++){
        _classifiers[i].resize(factor);
    }
}
    

void CascadeClassifier::save(std::string path){
    std::ofstream ofs(path.c_str());
    ofs << FILE_VERSION << '\n' << std::setprecision(17) << (*this);
    ofs.close();
    if(!ofs) throw std::runtime_error("Cascade could not be written: " + path);
}

void CascadeClassifier::load(std::string path){
    std::ifstream ifs(path.c_str());
    if(!ifs) throw std::runtime_error("Cascade could not be opened: " + path);

    std::string version;
    ifs >> version;
    if(version!=FILE_VERSION){
        throw std::runtime_error(path + " is not a version 2 cascade. Cascades trained before the features were normalised have to be trained again.");
    }

    _classifiers.clear();
    ifs >> (*this);
    if(!ifs || _classifiers.empty()) throw std::runtime_error("Cascade is damaged: " + path);
}

std::ostream& operator<<(std::ostream& os, const CascadeClassifier& cc){
    os << cc._classifiers.size() << '\n';
    for(register int i=0;i<cc._classifiers.size();i++){
        os << cc._classifiers[i];
    }

    return os;
};

std::istream& operator>>(std::istream& is, CascadeClassifier& cc){
    int size;
    is >> size;
    for(register int i=0;i<size && is;i++){
        Classifier c;
        is >> c;
        cc._classifiers.push_back(c);
    }

    return is;
}