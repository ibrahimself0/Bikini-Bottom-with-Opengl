#include <bb/Application.h>

#include <exception>
#include <iostream>

int main()
{
    try
    {
        bb::Application app;
        return app.Run();
    }
    catch (const std::exception& error)
    {
        std::cerr << "Bikini Bottom error: " << error.what() << '\n';
        return 1;
    }
}
