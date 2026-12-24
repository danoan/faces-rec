#ifndef __CLASSIFICATION_TABLE__
#define __CLASSIFICATION_TABLE__

#include <cstdlib>
#include <stdint.h>
#include <functional>
#include <vector>
#include <algorithm>

#include "classifier/headers/classifier.h"
#include "trainingImage.h"
#include "trainingSet.h"
#include "tableItem.h"

/*The AdaBoost weight of each training image*/
class ClassificationTable{
public:
    /*A row of the table of one feature*/
    struct Row{
        double value;
        int image;
        bool operator<(const Row& r) const{return value<r.value;};
    };

private:
    std::vector<double> _weights;
    double _t_plus,_t_minus;

    /*
    For each feature, the images sorted by its value. The weights change after each round but this order
    does not, so it is computed once for each stage. SAME marks an image whose value is equal to the next one.
    */
    std::vector<uint32_t> _order;
    static const uint32_t SAME = 0x80000000u;

    static void sortRows(std::vector<Row>& rows, uint32_t* order);
    TableItem bestCut(const uint32_t* order, const FeatureMask& fm, TrainingSet& ts) const;

    /*The weight of each image, in the column of its type*/
    struct Weight{ double plus, minus; };
    std::vector<Weight> _split;
    void splitWeights(TrainingSet& ts);

public:
    ClassificationTable():_t_plus(0),_t_minus(0){};

    void initTable(TrainingSet& ts);

    /*
    Sorts the images for every feature, to make the rounds that follow fast. It needs 4 bytes for each image
    and feature: when that is more than max_bytes it does nothing, returns false, and each round sorts them again.
    stop is asked often, by the thread that calls this. When it is true the work is left unfinished.
    */
    bool sortImages(const std::vector<FeatureMask>& features, TrainingSet& ts, int nthreads, const std::function<bool()>& stop=std::function<bool()>(), double max_bytes=5e9);
    bool sorted() const{return !_order.empty();};

    /*
    The threshold and direction with the smallest weighted error for this feature.
    rows is only working space: give one to each thread.
    */
    TableItem getBestTableItem(const FeatureMask& fm, TrainingSet& ts, std::vector<Row>& rows) const;

    /*The same, for features[i] of sortImages*/
    TableItem getBestTableItem(size_t i, const FeatureMask& fm, TrainingSet& ts) const;
    void updateWeights(double b_t, const Hypothesy& best, TrainingSet& ts);

    const std::vector<double>& weights() const{return _weights;};
};

#endif
