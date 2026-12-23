#include "../headers/basic.h"

struct timeval stop,start;
FilePrint* Logger::logger;
FilePrint* Logger::cuda;
FilePrint* Logger::debug;
FilePrint* Logger::feat_anal;

void startClock(){
    gettimeofday(&start,NULL);
}

void stopClock(std::string testName){
    gettimeofday(&stop,NULL);
    double seg = (stop.tv_sec-start.tv_sec) + (stop.tv_usec-start.tv_usec)/1e6;

    printf("TEMPO EXECUCAO (%s): %.3f seg\n",testName.c_str(),seg);
}

void Logger::init(std::string folder){
    startClock();
    char time_str[12];
    sprintf(time_str,"%lu",start.tv_sec);

    Logger::logger = new FilePrint(folder + "/log_" + time_str + ".txt",true);
    Logger::cuda = new FilePrint(folder + "/cuda_" + time_str + ".txt",Config::CUDA_DEBUG);
    Logger::debug = new FilePrint(folder + "/debug_" + time_str + ".txt",true);
    Logger::feat_anal = new FilePrint(folder + "/feat_anal_" + time_str + ".txt",Config::ANALYSIS_DEBUG);        
}


