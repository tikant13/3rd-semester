#include "../test.h"

// Для вызова из Stopwatch и BenchmarkDotNet
#ifdef _WIN32
#define EXPORT __declspec(dllexport)
#else
#define EXPORT
#endif

extern "C" EXPORT int runTest(int method, int n, int steps){
    if (method < 0 || method > 5 || n < 1 || n > 16 || steps < 1 || steps > 100000){
        return -1;
    }
    try {
        Test test(method + 1, n, steps);
        return test.Run();
    } catch (...){
        return -1;
    }
}
