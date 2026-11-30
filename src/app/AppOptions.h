#pragma once
#include <string>

// cli options for the application
struct AppOptions
{
	int sphereCount = 10000; // default sphere count
	int seed = 1; // randomness seed
	bool vsync = true;
	int recordFrames = 0; // number of frames to record or 0 for no recording
	int recordWarmupFrames = 120; // frames to run before recording starts
	std::string recordFile = "profiler-results.csv"; // path to recording csv data output
};

AppOptions ParseOptions(int argc, char* argv[]);
