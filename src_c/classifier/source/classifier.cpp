#include "../headers/classifier.h"


int ClassifierInterface::isFace(const IntegralImage &ii, const Subwindow &sw, double ac) const{
    double score;
    return evaluate(ii,sw,ac,&score) ? 1 : 0;
}

int ClassifierInterface::isFace(const IntegralImage &ii, const Subwindow &sw) const{
    return isFace(ii,sw,-1.0);
}

int ClassifierInterface::isFace(const IntegralImage &ii, double ac) const{
    Point wr;
    wr.x=Config::ARDIS_WIDTH;
    wr.y=Config::ARDIS_HEIGHT;

    return isFace(ii,Subwindow(0,0,wr,1,1),ac);
}

int ClassifierInterface::isFace(const IntegralImage &ii) const{
    return isFace(ii,-1.0);
}

double Classifier::votes(const IntegralImage &ii, const Subwindow &sw) const{
    double sigma = ii.deviation(sw._x,sw._y,sw._size.x,sw._size.y);
    double yes=0;
    double all=0;

    for(size_t i=0;i<_hypothesis.size();++i){
        const Hypothesy& h = _hypothesis[i];
        yes += h._alpha*h_function( ii.filter(h._fm,h._fm.locationIn(sw),sigma), h._direction, h._threshold );
        all += h._alpha;
    }

    return all>0 ? yes/all : 1;
}

bool Classifier::evaluate(const IntegralImage &ii, const Subwindow &sw, double ac, double* score) const{
    *score = votes(ii,sw) - (ac<0?_ac:ac);
    return *score>=0;
}

void Classifier::resize(double factor){
    for(int i=0;i<_hypothesis.size();i++){
        _hypothesis[i]._fm.resizeMask(factor);
    }
}

namespace ClassifierCheckFunctions{
    int checkData(ulong** data, Point size, void* vp){
        if(vp==NULL){return 1;}

        ClassifierInterface* cc = (ClassifierInterface*) vp;
        IntegralImage ii(data,size,false);
        return cc->isFace(ii);
    }
}

std::ostream& operator<<(std::ostream& os, const Hypothesy& h){
    os << h._threshold << '\n';
    os << h._direction << '\n';
    os << h._alpha << '\n';
    os << h._fm << '\n';

    return os;
}

std::istream& operator>>(std::istream& is, Hypothesy& h){
    is >> h._threshold;
    is >> h._direction;
    is >> h._alpha;
    is >> h._fm;

    return is;
}

std::ostream& operator<<(std::ostream& os, const Classifier& c){
    os << c._ac << '\n';
    
    os << c._ardis.x << '\n';
    os << c._ardis.y << '\n';

    os << c._hypothesis.size() << '\n';
    for(register int i=0;i<c._hypothesis.size();i++){
        os << c._hypothesis[i];
    }

    return os;
}

std::istream& operator>>(std::istream& is, Classifier& c){    
    is >> c._ac;

    is >> c._ardis.x;
    is >> c._ardis.y;

    int size;
    is >> size;
    for(register int i=0;i<size;i++){
        Hypothesy h;
        is >> h;
        c._hypothesis.push_back(h);
    }

    return is;
}
