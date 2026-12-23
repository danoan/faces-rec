#include "../headers/featureMask.h"

FeatureMask::FeatureMask(Mask mask,Point location,ulong id){
    this->_original_mask = mask;
    this->_original_location = location;
    this->_original_size = mask._size;

    this->_mask = mask;
    this->_location = location;

    this->_id = id;
}

void FeatureMask::resizeMask(double factor){
    // Mask Rescale
    this->_mask = this->_mask.rescale(factor,this->_original_size);
}

Point FeatureMask::locationIn(const Subwindow &sw) const{
    Point p;
    p.y = (ulong) floor( this->_original_location.y*sw._ce ) + sw._y;
    p.x = (ulong) floor( this->_original_location.x*sw._ce ) + sw._x;
    return p;
}

void FeatureMask::repositionMask(Subwindow &sw){
    this->_location = locationIn(sw);
}

std::ostream& operator<<(std::ostream& os, const FeatureMask& fm){
    os << fm._id << '\n';
    
    os << fm._original_location.x << '\n';
    os << fm._original_location.y << '\n';

    os << fm._original_size.x << '\n';
    os << fm._original_size.y << '\n';

    os << fm._location.x << '\n';
    os << fm._location.y << '\n';

    os << fm._mask;
    os << fm._original_mask;

    return os;
}

std::istream& operator>>(std::istream& is, FeatureMask& fm){
    is >> fm._id;

    is >> fm._original_location.x;
    is >> fm._original_location.y;

    is >> fm._original_size.x;
    is >> fm._original_size.y;

    is >> fm._location.x;
    is >> fm._location.y;

    is >> fm._mask;
    is >> fm._original_mask;

    return is;

}

void FeatureMask::asPlainVector(PlainWriter<ulong>& pw, const FeatureMask& fm){
	pw.write(fm._id);
	
	pw.write(fm._original_location.x);
	pw.write(fm._original_location.y);
	
	pw.write(fm._original_size.x);
	pw.write(fm._original_size.y);
	
	pw.write(fm._location.x);
	pw.write(fm._location.y);
	
	Mask::asPlainVector(pw,fm._mask);
	Mask::asPlainVector(pw,fm._original_mask);
}

FeatureMask FeatureMask::fromPlainVector(PlainWriter<ulong>& pw){
	FeatureMask fm;
	fm._id = pw.read();
	
	fm._original_location.x = pw.read();
	fm._original_location.y = pw.read();
	
	fm._original_size.x = pw.read();
	fm._original_size.y = pw.read();
	
	fm._location.x = pw.read();
	fm._location.y = pw.read();
	
	fm._mask = Mask::fromPlainVector(pw);
	fm._original_mask = Mask::fromPlainVector(pw);

	return fm;
}
