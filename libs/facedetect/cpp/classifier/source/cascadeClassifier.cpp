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
    

/*A feature outside of the window, or too small to be divided in blocks, would read outside of the image*/
static bool valid(const FeatureMask& fm, const Point& ardis){
    const Point& at = fm._original_location;
    const Point& size = fm._original_size;
    if(at.x>ardis.x || at.y>ardis.y || size.x>ardis.x-at.x || size.y>ardis.y-at.y) return false;

    static const ulong MIN_WIDTH[] = {2,1,3,1,2};     //By type of mask, see Mask
    static const ulong MIN_HEIGHT[] = {1,2,1,3,2};
    ulong type = fm._original_mask._createMaskId;
    return type<5 && fm._mask._createMaskId==type && size.x>=MIN_WIDTH[type] && size.y>=MIN_HEIGHT[type];
}

static bool valid(const std::vector<Classifier>& stages){
    static const ulong MAX_WINDOW = 1000;
    if(stages.empty()) return false;

    const Point& ardis = stages[0]._ardis;
    if(ardis.x<1 || ardis.y<1 || ardis.x>MAX_WINDOW || ardis.y>MAX_WINDOW) return false;
    for(size_t i=0;i<stages.size();i++){
        if(stages[i]._ardis.x!=ardis.x || stages[i]._ardis.y!=ardis.y) return false;
        for(size_t h=0;h<stages[i]._hypothesis.size();h++) if(!valid(stages[i]._hypothesis[h]._fm,ardis)) return false;
    }
    return true;
}

void CascadeClassifier::write(std::ostream& os) const{
    os << FILE_VERSION << '\n' << std::setprecision(17) << (*this);
}

void CascadeClassifier::save(std::string path) const{
    std::ofstream ofs(path.c_str());
    write(ofs);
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
    if(!ifs || !valid(_classifiers)) throw std::runtime_error("Cascade is damaged: " + path);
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