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

void FeatureMask::drawOnCanvas(char* canvas,Point ardis, Point location, MaskBlock b, int color){
    for(int i=b.a().x;i<=b.b().x;i++){
        for(int j=b.a().y;j<=b.c().y;j++){

            if(color==0){
                canvas[ (j+location.y)*ardis.x+ (i+location.x) ] = '0';
            }else{
                canvas[ (j+location.y)*ardis.x+ (i+location.x) ] = 'X';
            }
            
        }
    }
}

void FeatureMask::drawFeatureMask(Point ardis){
    int canvas_size = ardis.x*ardis.y;
    char* canvas = (char*) malloc(sizeof(char)*canvas_size);

    for(int i=0;i<canvas_size;i++){
        canvas[i]=' ';
    }
    
    printf("Size:  %d %d\n",_original_size.x,_original_size.y);
    printf("Loc:   %d %d\n",_original_location.x,_original_location.y);
    printf("Block: %d %d\n",_original_mask._white.size(),_original_mask._black.size());
    printf("White: %d %d\n",_original_mask._white[0]._w,_original_mask._white[0]._h);


    for(int i=0;i<_original_mask._white.size();i++){
        drawOnCanvas( canvas, ardis, _original_location , _original_mask._white[i], 0 );    
    }

    for(int i=0;i<_original_mask._black.size();i++){
        drawOnCanvas( canvas, ardis, _original_location , _original_mask._black[i], 1 );
    }
    
    for(int i=0;i<ardis.y;i++){
        for(int j=0;j<ardis.x;j++){
            printf("%c",canvas[i*ardis.x+j]);
        }
        printf("\n");
    }

    free(canvas);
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
