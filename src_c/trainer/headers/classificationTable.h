#ifndef __CLASSIFICATION_TABLE__
#define __CLASSIFICATION_TABLE__

#include <cstdlib>
#include <vector>
#include <algorithm>

#include "../../classifier/headers/classifier.h"
#include "trainingImage.h"
#include "trainingSet.h"
#include "tableItem.h"

/*The AdaBoost weight of each training image*/
class ClassificationTable{
private:
    std::vector<double> _weights;
    double _t_plus,_t_minus;

public:
    /*A row of the table of one feature*/
    struct Row{
        double value;
        int image;
        bool operator<(const Row& r) const{return value<r.value;};
    };

    ClassificationTable():_t_plus(0),_t_minus(0){};

    void initTable(TrainingSet& ts);

    /*
    The threshold and direction with the smallest weighted error for this feature. _fm is not filled.
    rows is only working space: give one to each thread.
    */
    TableItem getBestTableItem(const FeatureMask& fm, TrainingSet& ts, std::vector<Row>& rows) const;
    void updateWeights(double b_t, const Hypothesy& best, TrainingSet& ts);

    const std::vector<double>& weights() const{return _weights;};
};

#endif
