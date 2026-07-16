#include "app/TopOptApplication.h"

#include <cstdlib>
#include <exception>
#include <iostream>

int main()
{
    try
    {
        topopt::TopOptApplication application;
        return application.run();
    }
    catch (const std::exception &exception)
    {
        std::cerr << "Fatal error: " << exception.what() << std::endl;
    }
    catch (...)
    {
        std::cerr << "Fatal error: unknown exception." << std::endl;
    }
    return EXIT_FAILURE;
}
