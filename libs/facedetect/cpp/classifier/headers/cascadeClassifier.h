#ifndef __CASCADE_CLASSIFIER__
#define __CASCADE_CLASSIFIER__

#include "classifier.h"

#include <string>
#include <fstream>
#include <vector>

class CascadeClassifier:public ClassifierInterface{
public:
    std::vector<Classifier> _classifiers;

    inline void addClassifier(Classifier& cl){_classifiers.push_back(cl);};
    using ClassifierInterface::isFace;

    /*Every stage has to accept the subwindow. The score is the average over the stages*/
    bool evaluate(const IntegralImage &ii, const Subwindow &sw, double ac, double* score) const;
    ClassifierInterface* clone() const{return new CascadeClassifier(*this);};

    void resize(double factor); 

    /*
    The first line of the file tells the version of the format. Files without it are from before the features
    were normalised: their thresholds mean something else, so load refuses them. Both throw std::runtime_error.
    */
    void save(std::string path) const;
    void write(std::ostream& os) const;     //What save puts in the file
    void load(std::string path);
};

std::ostream& operator<<(std::ostream& os, const CascadeClassifier& cc);
std::istream& operator>>(std::istream& is, CascadeClassifier& cc);
#endif
