#ifndef __PARALLEL__
#define __PARALLEL__

#include <thread>
#include <vector>

/*
Calls f(0) to f(n-1) at the same time. f(0) is called by the thread that calls this, so with n=1 no thread is created
and it also works where there are none.
*/
template<class F> void inParallel(int n, F f){
    std::vector<std::thread> threads;
    for(int t=1;t<n;t++) threads.push_back( std::thread(f,t) );
    f(0);
    for(size_t t=0;t<threads.size();t++) threads[t].join();
}

#endif
