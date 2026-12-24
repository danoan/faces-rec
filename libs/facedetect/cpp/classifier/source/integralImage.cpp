#include "../headers/integralImage.h"

void IntegralImage::init(ulong**& data,Point size, bool copy){
	if(copy){
		_data = (ulong**) malloc(sizeof(ulong*)*size.y);
		for(int i=0;i<size.y;i++){
			_data[i] = (ulong*) malloc(sizeof(ulong)*size.x);
			for(int j=0;j<size.x;j++){
				_data[i][j] = data[i][j];
			}
		}		
	}else{
		_data=data;
	}	
	computeSquares();
}

IntegralImage::IntegralImage(const unsigned char* pixels, int width, int height):_copy(true){
	_size.x = width;
	_size.y = height;
	_data = (ulong**) malloc(sizeof(ulong*)*height);
	for(int y=0;y<height;y++){
		_data[y] = (ulong*) malloc(sizeof(ulong)*width);
		ulong line_sum=0;
		for(int x=0;x<width;x++){
			line_sum += pixels[(size_t) y*width+x];
			_data[y][x] = line_sum + (y>0?_data[y-1][x]:0);
		}
	}
	computeSquares();
}

IntegralImage::IntegralImage(ulong**& data,Point size, bool copy):_size(size),_copy(copy){
	init(data,size,copy);
}

IntegralImage::IntegralImage(ulong**& data,Point size):_size(size),_copy(true){
	init(data,size,true);
}

void IntegralImage::computeSquares(){
	_squares.resize(_size.x*_size.y);
	for(long y=0;y<_size.y;y++){
		ulong line_sum=0;
		ulong previous=0;		//Sum of the pixels of this line before x
		for(long x=0;x<_size.x;x++){
			ulong line = _data[y][x] - (y>0?_data[y-1][x]:0);
			ulong pixel = line - previous;
			previous = line;

			line_sum += pixel*pixel;
			_squares[y*_size.x+x] = line_sum + (y>0?_squares[(y-1)*_size.x+x]:0);
		}
	}
	_sigma = deviation(0,0,_size.x,_size.y);
}

long IntegralImage::sum(long x, long y, long w, long h) const{
	long r = _data[y+h-1][x+w-1];
	if(x>0) r -= _data[y+h-1][x-1];
	if(y>0) r -= _data[y-1][x+w-1];
	if(x>0 && y>0) r += _data[y-1][x-1];
	return r;
}

double IntegralImage::deviation(long x, long y, long w, long h) const{
	const uint64_t* bottom = &_squares[(y+h-1)*_size.x];
	const uint64_t* top = y>0 ? &_squares[(y-1)*_size.x] : NULL;

	double squares = bottom[x+w-1];
	if(x>0) squares -= bottom[x-1];
	if(top) squares -= top[x+w-1];
	if(x>0 && top) squares += top[x-1];

	double n = w*h;
	double mean = sum(x,y,w,h)/n;
	double variance = squares/n - mean*mean;

	return variance>1 ? sqrt(variance) : 1;
}

double IntegralImage::blocksMean(const std::vector<MaskBlock> &b, const Point& location) const{
	double total=0, area=0;
	for(size_t i=0;i<b.size();++i){
		total += sum(location.x+b[i]._points[0].x, location.y+b[i]._points[0].y, b[i]._w, b[i]._h);
		area += b[i]._w*b[i]._h;
	}
	return area>0 ? total/area : 0;
}

double IntegralImage::filter(const FeatureMask &fm, const Point& location, double sigma) const{
	if( location.x+fm._mask._size.x > _size.x || location.y+fm._mask._size.y > _size.y ){
		return 0;
	}
	return ( blocksMean(fm._mask._black,location) - blocksMean(fm._mask._white,location) )/sigma;
}

double IntegralImage::filter(const FeatureMask &fm) const{
	return filter(fm,fm._location,_sigma);
}
