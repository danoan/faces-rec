#include "../headers/classificationTable.h"

#include <atomic>
#include <thread>

void ClassificationTable::initTable(TrainingSet& ts){
    double ipw = 1.0/(2*ts._faces.size());
    double inw = 1.0/(2*ts._scenes.size());

    Logger::debug->log("INIT TABLE: FACES: %lf SCENES: %lf\n",ipw,inw);

    _weights.clear();
    for(int i=0;i<ts.size();i++){
        _weights.push_back( ts.get(i)->_tt==FACE ? ipw : inw );
    }
    _t_plus = _t_minus = 0.5;
    _order.clear();
    splitWeights(ts);

    Logger::debug->log("TOTAL ELEMENTS TRAINING: %d\n",(int) _weights.size());
}

void ClassificationTable::splitWeights(TrainingSet& ts){
    _split.resize(_weights.size());
    for(size_t i=0;i<_weights.size();i++){
        bool is_face = ts.get(i)->_tt==FACE;
        _split[i].plus = is_face ? _weights[i] : 0;
        _split[i].minus = is_face ? 0 : _weights[i];
    }
}

void ClassificationTable::sortRows(std::vector<Row>& rows, uint32_t* order){
    std::sort(rows.begin(),rows.end());
    for(size_t i=0;i<rows.size();i++){
        bool same = i+1<rows.size() && rows[i+1].value-rows[i].value<=1e-9;
        order[i] = rows[i].image | (same ? SAME : 0);
    }
}

void ClassificationTable::sortImages(const std::vector<FeatureMask>& features, TrainingSet& ts, int nthreads, double max_bytes){
    size_t n = ts.size();
    _order.clear();
    if( (double) n*features.size()*sizeof(uint32_t) > max_bytes ){
        printf("%d images x %d features do not fit in memory: training will be slow\n",(int) n,(int) features.size());
        return;
    }
    _order.resize(n*features.size());

    const size_t CHUNK = 64;
    std::atomic<size_t> next(0);
    std::vector<std::thread> threads;
    for(int t=0;t<nthreads;t++){
        threads.push_back( std::thread([&](){
            std::vector<Row> rows(n);
            std::vector<double> values(CHUNK*n);
            for(size_t from=next.fetch_add(CHUNK); from<features.size(); from=next.fetch_add(CHUNK)){
                size_t size = std::min(CHUNK,features.size()-from);

                //All the features of one image at a time, while it is in the cache
                for(size_t i=0;i<n;i++){
                    TrainingImage* ti = ts.get(i);
                    for(size_t f=0;f<size;f++) values[f*n+i] = ti->filter(features[from+f]);
                }
                for(size_t f=0;f<size;f++){
                    for(size_t i=0;i<n;i++){
                        rows[i].value = values[f*n+i];
                        rows[i].image = i;
                    }
                    sortRows(rows,&_order[(from+f)*n]);
                }
            }
        }) );
    }
    for(size_t t=0;t<threads.size();t++) threads[t].join();
}

TableItem ClassificationTable::getBestTableItem(const FeatureMask& fm, TrainingSet& ts, std::vector<Row>& rows) const{
    int n = ts.size();
    rows.resize(n);
    for(int i=0;i<n;i++){
        rows[i].value = ts.get(i)->filter(fm);
        rows[i].image = i;
    }
    std::vector<uint32_t> order(n);
    sortRows(rows,&order[0]);
    return bestCut(&order[0],fm,ts);
}

TableItem ClassificationTable::getBestTableItem(size_t i, const FeatureMask& fm, TrainingSet& ts) const{
    return bestCut(&_order[i*_weights.size()],fm,ts);
}

TableItem ClassificationTable::bestCut(const uint32_t* order, const FeatureMask& fm, TrainingSet& ts) const{
    int n = _weights.size();
    double s_plus=0;     //Weight of the faces above the cut
    double s_minus=0;    //Weight of the scenes above the cut

    double best=1.0;
    int best_i=-1;
    int direction=1;

    //The cut goes between i and i+1. It cannot separate images with the same value.
    for(int i=n-1;i>=0;i--){
        if( (order[i]&SAME)==0 ){
            double e1 = s_plus + (_t_minus - s_minus);   //Error of: faces are below the cut
            double e2 = s_minus + (_t_plus - s_plus);    //Error of: faces are above the cut
            double e = std::min(e1,e2);

            if(e<best){
                best = e;
                best_i = i;
                direction = e1<e2 ? 1 : -1;
            }
        }

        const Weight& w = _split[order[i]&~SAME];
        s_plus += w.plus;
        s_minus += w.minus;
    }

    TableItem item(0,0,FACE,std::max(0.0,best),direction);    //Rounding can leave the error slightly negative
    if(best_i>=0){
        double below = ts.get(order[best_i]&~SAME)->filter(fm);
        item._filter_value = best_i==n-1 ? below+1 : (below + ts.get(order[best_i+1]&~SAME)->filter(fm))/2;
    }
    return item;
}

void ClassificationTable::updateWeights(double b_t, const Hypothesy& h, TrainingSet& ts){
    _t_plus=0.0;
    _t_minus=0.0;

    for(int i=0;i<ts.size();i++){
        TrainingImage* ti = ts.get(i);
        bool is_face = ti->_tt==FACE;
        bool said_face = h_function( ti->filter(h._fm), h._direction, h._threshold )==1;

        if(is_face==said_face) _weights[i] *= b_t;
        (is_face ? _t_plus : _t_minus) += _weights[i];
    }

    double normal_factor = 1.0/(_t_plus+_t_minus);
    for(size_t i=0;i<_weights.size();i++) _weights[i] *= normal_factor;

    _t_plus*= normal_factor;
    _t_minus*= normal_factor;
    splitWeights(ts);

    Logger::debug->log("END FEATURE CHOOSEN\n NORMAL %lf T+:%lf T-%lf SUM: %lf\n",normal_factor,_t_plus,_t_minus,_t_plus+_t_minus);
}
