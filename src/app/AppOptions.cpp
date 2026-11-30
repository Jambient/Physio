#include <algorithm>
#include <exception>
#include <iostream>

#include "AppOptions.h"
#include "Definitions.h"

AppOptions ParseOptions(int argc, char* argv[])
{
	AppOptions options;

	for (int i = 1; i < argc; i++)
	{
		const std::string arg = argv[i];

		// doesnt require any values
		if (arg == "--no-vsync")
		{
			options.vsync = false;
			continue;
		}

		if (i + 1 >= argc) break;
		const std::string value = argv[i + 1];

		try
		{
			if (arg == "--spheres") options.sphereCount = std::clamp(std::stoi(value), 1, MAX_OBJECTS);
			else if (arg == "--seed") options.seed = std::stoi(value);
			else if (arg == "--record") options.recordFrames = std::max(std::stoi(value), 0);
			else if (arg == "--warmup") options.recordWarmupFrames = std::max(std::stoi(value), 1);
			else if (arg == "--out") options.recordFile = value;
			else continue;
		}
		catch (const std::exception&)
		{
			std::cerr << "Invalid value for " << arg << ": " << value << "\n";
		}

		i++;
	}

	return options;
}
