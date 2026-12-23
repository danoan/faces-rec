#ifndef __CLASSIFIER__
#define __CLASSIFIER__

#include "../../util/headers/basic.h"
#include "../../feature/headers/libfeature.h"

#include "integralImage.h"

class Hypothesy{
public:	
	double _threshold;
	long _direction;
	double _alpha;
	FeatureMask _fm;

	Hypothesy(){};
	Hypothesy(double t, long d, double a, FeatureMask fm): _threshold(t), _direction(d), _alpha(a), _fm(fm){};
	
	double threshold(){return _threshold; };
	void threshold(double t){ _threshold = t; };

	long direction(){return _direction; };
	void direction(long d){ _direction = d; };	

	double alpha(){return _alpha;};
	void alpha(double a){ _alpha = a;};

	FeatureMask fm(){return _fm;};
	void fm(FeatureMask f){ _fm = f;};
};

class ClassifierInterface{
public:
	virtual ~ClassifierInterface(){};

	/*
	Is there a face in the subwindow? If so, score tells by how much the votes exceed what was needed.
	ac replaces the acceptance coefficient(s) found by the training, unless it is negative.
	*/
	virtual bool evaluate(const IntegralImage &ii, const Subwindow &sw, double ac, double* score) const = 0;

	/*The caller has to delete it*/
	virtual ClassifierInterface* clone() const = 0;

	int isFace(const IntegralImage &ii, const Subwindow &sw, double ac) const;
	int isFace(const IntegralImage &ii, double ac) const;
	int isFace(const IntegralImage &ii, const Subwindow &sw) const;
	int isFace(const IntegralImage &ii) const;

	virtual void resize(double factor) = 0;
};

class Classifier:public ClassifierInterface{
public:
	using ClassifierInterface::isFace;
	Point _ardis;
	double _ac;
	std::vector<Hypothesy> _hypothesis;

	Classifier():_ac(0.5){};

	/*Share of the votes (from 0 to 1) that say the subwindow has a face*/
	double votes(const IntegralImage &ii, const Subwindow &sw) const;

	bool evaluate(const IntegralImage &ii, const Subwindow &sw, double ac, double* score) const;
	ClassifierInterface* clone() const{return new Classifier(*this);};

	void resize(double factor);

	inline Point ardis(){return _ardis;};
	inline void ardis(Point p){_ardis=p;};

	inline std::vector<Hypothesy> hypothesis(){return _hypothesis;};
	inline void addHypothesy(Hypothesy &h){_hypothesis.push_back(h);};

};

namespace ClassifierCheckFunctions{
	int checkData(ulong** data, Point size, void* vp);	
};


std::ostream& operator<<(std::ostream& os, const Hypothesy& h);
std::istream& operator>>(std::istream& is, Hypothesy& h);

std::ostream& operator<<(std::ostream& os, const Classifier& c);
std::istream& operator>>(std::istream& is, Classifier& c);

inline int h_function(double filter, long direction, double threshold){
	if( (direction*filter)>(direction*threshold) ){
		return 0;
	}else{
		return 1;
	}
}

#endif