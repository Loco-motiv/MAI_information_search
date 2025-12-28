#include "SearchEngine.h"

#include <iostream>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#endif

int main()
{
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    _setmode(_fileno(stdin), _O_U16TEXT);
#endif

    try
    {
        SearchEngine app;
        app.init("config.yaml");
        app.run_search_ui();
    }
    catch (const std::exception& e)
    {
        std::cerr << "FATAL ERROR: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}