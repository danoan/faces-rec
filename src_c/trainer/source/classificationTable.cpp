#include "../headers/classificationTable.h"

void ClassificationTable::initTable(TrainingSet& ts){
    double ipw = 1.0/(2*ts._faces.size());
    double inw = 1.0/(2*ts._scenes.size());

    Logger::debug->log("INIT TABLE: FACES: %lf SCENES: %lf\n",ipw,inw);

    _weights.clear();
    for(int i=0;i<ts.size();i++){
        _weights.push_back( ts.get(i)->_tt==FACE ? ipw : inw );
    }
    _t_plus = _t_minus = 0.5;

    Logger::debug->log("TOTAL ELEMENTS TRAINING: %d\n",(int) _weights.size());
}

TableItem ClassificationTable::getBestTableItem(const FeatureMask& fm, TrainingSet& ts, std::vector<Row>& rows) const{
    int n = ts.size();
    rows.resize(n);
    for(int i=0;i<n;i++){
        rows[i].value = ts.get(i)->filter(fm);
        rows[i].image = i;
    }
    std::sort(rows.begin(),rows.end());

    TableItem best(0,0,FACE,1.0,1);
    double s_plus=0;     //Weight of the faces above the cut
    double s_minus=0;    //Weight of the scenes above the cut

    //The cut goes between i and i+1. It cannot separate images with the same value.
    for(int i=n-1;i>=0;i--){
        if(i==n-1 || rows[i+1].value-rows[i].value > 1e-9){
            double e1 = s_plus + (_t_minus - s_minus);   //Error of: faces are below the cut
            double e2 = s_minus + (_t_plus - s_plus);    //Error of: faces are above the cut
            double e = std::min(e1,e2);

            if(e<best._error){
                best._error = e;
                best._direction = e1<e2 ? 1 : -1;
                best._filter_value = i==n-1 ? rows[i].value+1 : (rows[i].value+rows[i+1].value)/2;
            }
        }

        if(ts.get(rows[i].image)->_tt==FACE) s_plus += _weights[rows[i].image];
        else s_minus += _weights[rows[i].image];
    }

    best._error = std::max(0.0,best._error);    //Rounding can leave it slightly negative
    return best;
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

    Logger::debug->log("END FEATURE CHOOSEN\n NORMAL %lf T+:%lf T-%lf SUM: %lf\n",normal_factor,_t_plus,_t_minus,_t_plus+_t_minus);
}
