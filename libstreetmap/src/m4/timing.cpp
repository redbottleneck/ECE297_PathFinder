#include "timing.h"

Timer::Timer(const char* timer_name) : name(timer_name) {
    start = std::chrono::high_resolution_clock::now();
}

float Timer::getTimeMs(){
    auto cur = std::chrono::high_resolution_clock::now();
    auto elapsed_duration = cur - start;

    // Correct way: Cast the duration object to milliseconds first
    auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(elapsed_duration);

    // Then get the count of milliseconds
    return static_cast<float>(elapsed_ms.count());

    /* --- OR ---
       // Alternative correct way using floating point duration:
       using FpMilliseconds = std::chrono::duration<float, std::milli>;
       return std::chrono::duration_cast<FpMilliseconds>(elapsed_duration).count();
    */
}


void Timer::checkTime(){
    if(getTimeMs() > 49900){
        throw TimeUpException{};
    }
}

Timer::~Timer() {
    end = std::chrono::high_resolution_clock::now();
    duration = end - start;
    float ms = duration.count() * 1000.0f;
    if(PRINT)   std::cout << "*****TIMER: " << name << " took " << ms << "ms" << std::endl;
}