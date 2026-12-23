#ifndef __BASIC__
#define __BASIC__

#include <iostream>
#include <cstdio>
#include <cmath>
#include <string>

#include "base/headers/basic.h"
#include "log.h"
#include <sys/time.h>

void startClock();
void stopClock(std::string testName);

class Logger{
public:
    static FilePrint* logger;
    static FilePrint* cuda;
    static FilePrint* debug;

    static FilePrint* feat_anal;

    static void init(std::string folder);
};

#endif
