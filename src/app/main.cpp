#include <exception>
#include <iostream>

#include "Application.h"
#include "TrackerMacros.h"

int main(int argc, char* argv[])
{
	try
	{
		Application app(argc, argv);
		app.Run();
	}
	catch (const std::exception& error)
	{
		std::cerr << error.what() << "\n";
		return 1;
	}

	return 0;
}
