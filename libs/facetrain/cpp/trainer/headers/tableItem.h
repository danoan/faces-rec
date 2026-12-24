#ifndef __TABLE_ITEM__
#define __TABLE_ITEM__

#include "base/headers/basic.h"

/*The best cut of a feature*/
class TableItem{
public:
    double _filter_value;   //The threshold
    double _error;
    int _direction;

    TableItem():_filter_value(0),_error(1),_direction(1){};
    TableItem(double f, double e, int d):_filter_value(f),_error(e),_direction(d){};
};

#endif
