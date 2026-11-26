#include <exception>
#include <iostream>

#include "PatternsDemo.h"

int main()
{
    try
    {
        runPatternsDemo();
    }
    catch (const std::exception& ex)
    {
        std::cerr << "error: " << ex.what() << '\n';
        return 1;
    }
    return 0;
}
