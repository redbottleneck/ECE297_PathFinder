#pragma once
#include <iostream>
#include <chrono>
#include <thread>

// Printing flags
#define DEBUG 0
#define PRINT 1

// Timer class to measure how long an operation takes
// Instantiate it when you want to start timing
// Upon destruction it tells you the time in ms
// timing.h
class Timer {
private:
    // Pick ONE clock type and stick with it
    std::chrono::time_point<std::chrono::high_resolution_clock> start, end;
    std::chrono::duration<float> duration;
    const char* name;

public:
    Timer(const char* timer_name);
    float getTimeMs();
    void checkTime();   // Raises TimeUpException if 50 seconds has elapsed, should be called in every loop you want to checkTime in

    ~Timer();
};

// Exception to be raised once time (50s) is up
class TimeUpException: public std::exception{
public:
  const char* what();
};
