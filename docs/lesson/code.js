//Made by apps/lesson/extract_code.py, from the C++ code. Do not edit
const CODE = {
 "pixels": [
  {
   "file": "libs/facetrain/cpp/trainer/headers/imageSource.h",
   "line": 9,
   "text": "struct GreyImage{\n    int width,height;\n    std::vector<unsigned char> pixels;      //Row by row\n\n    GreyImage(int width=0, int height=0):width(width),height(height),pixels((size_t) width*height){};\n};"
  }
 ],
 "patterns": [
  {
   "file": "libs/facedetect/cpp/classifier/source/integralImage.cpp",
   "line": 82,
   "text": "double IntegralImage::blocksMean(const std::vector<MaskBlock> &b, const Point& location) const{\n    double total=0, area=0;\n    for(size_t i=0;i<b.size();++i){\n        total += sum(location.x+b[i]._points[0].x, location.y+b[i]._points[0].y, b[i]._w, b[i]._h);\n        area += b[i]._w*b[i]._h;\n    }\n    return area>0 ? total/area : 0;\n}"
  },
  {
   "file": "libs/facedetect/cpp/classifier/source/integralImage.cpp",
   "line": 91,
   "text": "double IntegralImage::filter(const FeatureMask &fm, const Point& location, double sigma) const{\n    if( location.x+fm._mask._size.x > _size.x || location.y+fm._mask._size.y > _size.y ){\n        return 0;\n    }\n    return ( blocksMean(fm._mask._black,location) - blocksMean(fm._mask._white,location) )/sigma;\n}"
  }
 ],
 "sums": [
  {
   "file": "libs/facedetect/cpp/classifier/source/integralImage.cpp",
   "line": 18,
   "text": "IntegralImage::IntegralImage(const unsigned char* pixels, int width, int height):_copy(true){\n    _size.x = width;\n    _size.y = height;\n    _data = (ulong**) malloc(sizeof(ulong*)*height);\n    for(int y=0;y<height;y++){\n        _data[y] = (ulong*) malloc(sizeof(ulong)*width);\n        ulong line_sum=0;\n        for(int x=0;x<width;x++){\n            line_sum += pixels[(size_t) y*width+x];\n            _data[y][x] = line_sum + (y>0?_data[y-1][x]:0);\n        }\n    }\n    computeSquares();\n}"
  },
  {
   "file": "libs/facedetect/cpp/classifier/source/integralImage.cpp",
   "line": 58,
   "text": "long IntegralImage::sum(long x, long y, long w, long h) const{\n    long r = _data[y+h-1][x+w-1];\n    if(x>0) r -= _data[y+h-1][x-1];\n    if(y>0) r -= _data[y-1][x+w-1];\n    if(x>0 && y>0) r += _data[y-1][x-1];\n    return r;\n}"
  }
 ],
 "rule": [
  {
   "file": "libs/facedetect/cpp/classifier/headers/classifier.h",
   "line": 85,
   "text": "inline int h_function(double filter, long direction, double threshold){\n    if( (direction*filter)>(direction*threshold) ){\n        return 0;\n    }else{\n        return 1;\n    }\n}"
  },
  {
   "file": "libs/facetrain/cpp/trainer/source/classificationTable.cpp",
   "line": 90,
   "text": "TableItem ClassificationTable::bestCut(const uint32_t* order, const FeatureMask& fm, TrainingSet& ts) const{\n    int n = _weights.size();\n    double s_plus=0;     //Weight of the faces above the cut\n    double s_minus=0;    //Weight of the scenes above the cut\n\n    double best=1.0;\n    int best_i=-1;\n    int direction=1;\n\n    //The cut goes between i and i+1. It cannot separate images with the same value.\n    for(int i=n-1;i>=0;i--){\n        if( (order[i]&SAME)==0 ){\n            double e1 = s_plus + (_t_minus - s_minus);   //Error of: faces are below the cut\n            double e2 = s_minus + (_t_plus - s_plus);    //Error of: faces are above the cut\n            double e = std::min(e1,e2);\n\n            if(e<best){\n                best = e;\n                best_i = i;\n                direction = e1<e2 ? 1 : -1;\n            }\n        }\n\n        const Weight& w = _split[order[i]&~SAME];\n        s_plus += w.plus;\n        s_minus += w.minus;\n    }\n\n    TableItem item(0,std::max(0.0,best),direction);    //Rounding can leave the error slightly negative\n    if(best_i>=0){\n        double below = ts.get(order[best_i]&~SAME)->filter(fm);\n        item._filter_value = best_i==n-1 ? below+1 : (below + ts.get(order[best_i+1]&~SAME)->filter(fm))/2;\n    }\n    return item;\n}"
  }
 ],
 "every": [
  {
   "file": "libs/facetrain/cpp/features/source/facesFeatureFactory.cpp",
   "line": 3,
   "text": "FacesFeatureFactory::FacesFeatureFactory(Point window, int step, int width, int height){\n    FMF factories[5];\n\n    factories[0] = MaskTwoHorizontalFactory(window,step,step,1,width,height);\n    factories[1] = MaskTwoVerticalFactory(window,step,step,1,width,height);\n    factories[2] = MaskThreeHorizontalFactory(window,step,step,1,width,height);\n    factories[3] = MaskThreeVerticalFactory(window,step,step,1,width,height);\n    factories[4] = MaskDiagonalFactory(window,step,step,1,width,height);\n\n    int counter=0;\n    for(int i=0;i<5;i++){\n        while( factories[i].hasNext()==1 ){\n            _facesFeatures.push_back( factories[i].next(counter++) );\n        }        \n    }\n\n    _nextIndex=0;\n    _size=_facesFeatures.size();\n}"
  }
 ],
 "learning": [
  {
   "file": "libs/facetrain/cpp/trainer/source/trainer.cpp",
   "line": 106,
   "text": "bool Trainer::keepTraining(Classifier& cl, double* error){\n    const std::vector<FeatureMask>& features = _facesFactory._facesFeatures;\n    const int CHUNK = 64;\n\n    int nthreads = std::max(1,_options.threads);\n    std::vector<TableItem> best(nthreads);\n    std::vector<int> best_feature(nthreads,-1);\n    std::atomic<int> next(0);\n\n    inParallel(nthreads,[&](int t){\n        std::vector<ClassificationTable::Row> rows;\n        for(int from=next.fetch_add(CHUNK); from<(int) features.size(); from=next.fetch_add(CHUNK)){\n            int to = std::min(from+CHUNK,(int) features.size());\n            for(int i=from;i<to;i++){\n                TableItem item = _ct.sorted() ? _ct.getBestTableItem(i,features[i],_tsm->trs()) : _ct.getBestTableItem(features[i],_tsm->trs(),rows);\n                if(item._error<best[t]._error){\n                    best[t] = item;\n                    best_feature[t] = i;\n                }\n            }\n        }\n    });\n\n    int b=0;\n    for(int t=1;t<nthreads;t++){\n        //On a tie the first feature wins, so that the result does not depend on the threads\n        if( best[t]._error<best[b]._error || (best[t]._error==best[b]._error && best_feature[t]<best_feature[b]) ) b=t;\n    }\n\n    double e_t = best[b]._error;\n    if(best_feature[b]<0 || e_t>=0.5-1e-9) return false;\n\n    double b_t = std::max(e_t/(1-e_t), MIN_BETA);\n    double a_t = log(1.0/b_t);\n\n    Hypothesy h(best[b]._filter_value, best[b]._direction, a_t, features[best_feature[b]]);\n    cl.addHypothesy(h);\n    cl._ardis = _options.window;\n\n    _ct.updateWeights(b_t,h,_tsm->trs());\n    if(error!=NULL) *error = e_t;\n    return true;\n}"
  },
  {
   "file": "libs/facetrain/cpp/trainer/source/classificationTable.cpp",
   "line": 126,
   "text": "void ClassificationTable::updateWeights(double b_t, const Hypothesy& h, TrainingSet& ts){\n    _t_plus=0.0;\n    _t_minus=0.0;\n\n    for(int i=0;i<ts.size();i++){\n        TrainingImage* ti = ts.get(i);\n        bool is_face = ti->_tt==FACE;\n        bool said_face = h_function( ti->filter(h._fm), h._direction, h._threshold )==1;\n\n        if(is_face==said_face) _weights[i] *= b_t;\n        (is_face ? _t_plus : _t_minus) += _weights[i];\n    }\n\n    double normal_factor = 1.0/(_t_plus+_t_minus);\n    for(size_t i=0;i<_weights.size();i++) _weights[i] *= normal_factor;\n\n    _t_plus*= normal_factor;\n    _t_minus*= normal_factor;\n    splitWeights(ts);\n\n}"
  }
 ],
 "cascade": [
  {
   "file": "libs/facedetect/cpp/classifier/source/classifier.cpp",
   "line": 21,
   "text": "double Classifier::votes(const IntegralImage &ii, const Subwindow &sw) const{\n    double sigma = ii.deviation(sw._x,sw._y,sw._size.x,sw._size.y);\n    double yes=0;\n    double all=0;\n\n    for(size_t i=0;i<_hypothesis.size();++i){\n        const Hypothesy& h = _hypothesis[i];\n        yes += h._alpha*h_function( ii.filter(h._fm,h._fm.locationIn(sw),sigma), h._direction, h._threshold );\n        all += h._alpha;\n    }\n\n    return all>0 ? yes/all : 1;\n}"
  },
  {
   "file": "libs/facedetect/cpp/classifier/source/cascadeClassifier.cpp",
   "line": 8,
   "text": "bool CascadeClassifier::evaluate(const IntegralImage &ii, const Subwindow &sw, double ac, double* score) const{\n    double total=0;\n    for(size_t i=0;i<_classifiers.size();i++){\n        if( !_classifiers[i].evaluate(ii,sw,ac,score) ){\n            return false;\n        }\n        total+=*score;\n    }\n\n    *score = _classifiers.empty() ? 0 : total/_classifiers.size();\n    return true;\n}"
  },
  {
   "file": "libs/facedetect/cpp/detector/source/detector.cpp",
   "line": 29,
   "text": "std::vector<Detection> suppressOverlaps(std::vector<Detection> detections, double max_overlap){\n    std::stable_sort(detections.begin(),detections.end(),betterScore);\n\n    std::vector<Detection> kept;\n    for(size_t i=0;i<detections.size();i++){\n        size_t k=0;\n        while(k<kept.size() && overlap(kept[k],detections[i])<=max_overlap) k++;\n\n        if(k<kept.size()) kept[k].merged += detections[i].merged;\n        else kept.push_back(detections[i]);\n    }\n    return kept;\n}"
  }
 ],
 "detector": [
  {
   "file": "libs/facedetect/cpp/detector/source/detector.cpp",
   "line": 61,
   "text": "std::vector<Detection> Detector::acceptedWindows(const ClassifierInterface& ci, const IntegralImage& ii, double ac) const{\n    SubwindowGenerator generator(ii._size,_wr,_shift_step,_min_face);\n    std::vector<double> scales = generator.scales(_ng);\n    std::vector<Detection> accepted;\n\n    for(size_t i=0;i<scales.size();i++){\n        std::unique_ptr<ClassifierInterface> resized(ci.clone());    //The classifier of the caller is not touched\n        resized->resize(scales[i]);\n\n        Subwindow sw(0,0,_wr,scales[i],i);\n        int step = generator.step(scales[i]);\n        for(sw._y=0; sw._y+sw._size.y<=ii._size.y; sw._y+=step){\n            for(sw._x=0; sw._x+sw._size.x<=ii._size.x; sw._x+=step){\n                double score;\n                if( resized->evaluate(ii,sw,ac,&score) ){\n                    Detection d = {sw._x, sw._y, (int) sw._size.x, (int) sw._size.y, score, 1};\n                    accepted.push_back(d);\n                }\n            }\n        }\n    }\n    return accepted;\n}"
  },
  {
   "file": "libs/facedetect/cpp/detector/source/detector.cpp",
   "line": 85,
   "text": "std::vector<Detection> Detector::detect(const ClassifierInterface& ci, const IntegralImage& ii, double ac) const{\n    return suppressNested( suppressOverlaps(acceptedWindows(ci,ii,ac),_max_overlap) );\n}"
  }
 ]
};
