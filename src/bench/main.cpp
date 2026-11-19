#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "Profiler.h"
#include "Scene.h"
#include "World.h"

struct Scenario
{
	int sphereCount;
	int threadCount;
};

struct PhaseStats
{
	std::string path;
	double mean;
	double p50;
	double p99;
	double max;
};

struct ScenarioResult
{
	int run;
	Scenario scenario;
	std::vector<PhaseStats> phases;
	double averageCollisions;
	double checksum;
};

struct BenchOptions
{
	std::string outputFile = "bench-results.csv";
	int runs = 1;
	int warmupSteps = 120;
	int measuredSteps = 600;
	uint32_t seed = 1;

	// setting either of these runs a single scenario instead of the full suite
	int sphereCount = 0;
	int threadCount = 0;
};

const float deltaTime = 1.0f / 60.0f;

void PrintUsage()
{
	std::cout << "Usage: physio_bench [options]\n"
		<< "  --out <file>      CSV to write results to (default bench-results.csv)\n"
		<< "  --runs <n>        times to repeat every scenario (default 1)\n"
		<< "  --warmup <n>      steps to run before measuring (default 120)\n"
		<< "  --steps <n>       steps to measure (default 600)\n"
		<< "  --seed <n>        seed used to spawn the spheres (default 1)\n"
		<< "  --spheres <n>     run one scenario with this many spheres instead of the suite\n"
		<< "  --threads <n>     run one scenario with this many threads instead of the suite\n";
}

// returns false if the arguments are invalid
bool ParseOptions(int argc, char* argv[], BenchOptions& options)
{
	for (int i = 1; i < argc; i++)
	{
		const std::string arg = argv[i];

		if (arg == "--help")
		{
			return false;
		}

		if (i + 1 >= argc)
		{
			std::cerr << "Missing value for " << arg << "\n";
			return false;
		}
		const std::string value = argv[++i];

		try
		{
			if (arg == "--out") options.outputFile = value;
			else if (arg == "--runs") options.runs = std::stoi(value);
			else if (arg == "--warmup") options.warmupSteps = std::stoi(value);
			else if (arg == "--steps") options.measuredSteps = std::stoi(value);
			else if (arg == "--seed") options.seed = static_cast<uint32_t>(std::stoul(value));
			else if (arg == "--spheres") options.sphereCount = std::stoi(value);
			else if (arg == "--threads") options.threadCount = std::stoi(value);
			else
			{
				std::cerr << "Unknown option " << arg << "\n";
				return false;
			}
		}
		catch (const std::exception&)
		{
			std::cerr << "Invalid value for " << arg << ": " << value << "\n";
			return false;
		}
	}

	if (options.runs < 1 || options.warmupSteps < 0 || options.measuredSteps < 1 ||
		options.sphereCount < 0 || options.sphereCount > MAX_OBJECTS || options.threadCount < 0)
	{
		std::cerr << "Option out of range\n";
		return false;
	}

	return true;
}

// nearest-rank percentile, values must already be sorted
double Percentile(const std::vector<double>& sortedValues, double percent)
{
	const size_t rank = static_cast<size_t>(std::ceil(percent / 100.0 * sortedValues.size()));
	return sortedValues[std::max<size_t>(rank, 1) - 1];
}

double PositionChecksum(const World& world)
{
	double checksum = 0.0;
	for (Entity entity : world.activeEntities)
	{
		checksum += world.positions[entity].x + world.positions[entity].y + world.positions[entity].z;
	}
	return checksum;
}

ScenarioResult RunScenario(const Scenario& scenario, const BenchOptions& options, int run)
{
	Profiler& profiler = Profiler::Get();
	profiler.Clear();

	PhysicsConfig config;
	config.buildCollisionsThreads = scenario.threadCount;
	config.processChunksThreads = scenario.threadCount;

	auto world = std::make_unique<World>(config);
	SpawnSpheres(*world, scenario.sphereCount, options.seed);

	for (int step = 0; step < options.warmupSteps; step++)
	{
		profiler.BeginFrame();
		world->Update(deltaTime);
		profiler.EndFrame();
	}

	size_t totalCollisions = 0;
	profiler.SetRecording(true);
	for (int step = 0; step < options.measuredSteps; step++)
	{
		profiler.BeginFrame();
		world->Update(deltaTime);
		profiler.EndFrame();

		totalCollisions += world->lastCollisionCount;
	}
	profiler.SetRecording(false);

	ScenarioResult result;
	result.run = run;
	result.scenario = scenario;
	result.averageCollisions = static_cast<double>(totalCollisions) / options.measuredSteps;
	result.checksum = PositionChecksum(*world);

	const std::vector<std::string> paths = profiler.GetNodePaths();
	const std::vector<std::vector<double>>& frames = profiler.GetRecordedFrames();

	for (size_t column = 0; column < paths.size(); column++)
	{
		std::vector<double> times;
		times.reserve(frames.size());
		for (const std::vector<double>& frame : frames)
		{
			times.push_back(column < frame.size() ? frame[column] : 0.0);
		}
		std::sort(times.begin(), times.end());

		double total = 0.0;
		for (double time : times)
		{
			total += time;
		}

		result.phases.push_back({ paths[column], total / times.size(), Percentile(times, 50.0), Percentile(times, 99.0), times.back() });
	}

	return result;
}

void PrintResult(const ScenarioResult& result)
{
	// the root node is the whole step
	const PhaseStats& frame = result.phases[0];

	std::cout << "Run: " << result.run << "\n";
	std::cout << "Sphere Count: " << result.scenario.sphereCount << "\n";
	std::cout << "Thread Count: " << result.scenario.threadCount << "\n";
	std::cout << "Step Mean (ms): " << frame.mean << "\n";
	std::cout << "Step p50 (ms): " << frame.p50 << "\n";
	std::cout << "Step p99 (ms): " << frame.p99 << "\n";
	std::cout << "Average Collisions: " << result.averageCollisions << "\n";
	// full precision so any change to the simulation shows up
	std::cout << "Checksum: " << std::setprecision(17) << result.checksum << std::setprecision(6) << "\n";
	std::cout << "\n";
}

bool WriteResults(const std::string& fileName, const std::vector<ScenarioResult>& results)
{
	std::ofstream file(fileName);
	if (!file) return false;

	file << "run,sphere_count,thread_count,phase,mean_ms,p50_ms,p99_ms,max_ms\n";
	for (const ScenarioResult& result : results)
	{
		for (const PhaseStats& phase : result.phases)
		{
			file << result.run << ","
				<< result.scenario.sphereCount << ","
				<< result.scenario.threadCount << ","
				<< phase.path << ","
				<< phase.mean << ","
				<< phase.p50 << ","
				<< phase.p99 << ","
				<< phase.max << "\n";
		}
	}

	return true;
}

int main(int argc, char* argv[])
{
	BenchOptions options;
	if (!ParseOptions(argc, argv, options))
	{
		PrintUsage();
		return 1;
	}

	const int hardwareThreads = static_cast<int>(std::thread::hardware_concurrency());

#ifndef NDEBUG
	std::cout << "Warning: using debug build\n\n";
#endif

	std::cout << "Hardware Threads: " << hardwareThreads << "\n";
	std::cout << "Compiler: MSVC " << _MSC_FULL_VER << "\n";
	std::cout << "Runs: " << options.runs << "\n";
	std::cout << "Warmup Steps: " << options.warmupSteps << "\n";
	std::cout << "Measured Steps: " << options.measuredSteps << "\n";
	std::cout << "Seed: " << options.seed << "\n";
	std::cout << "\n";

	std::vector<Scenario> scenarios;

	if (options.sphereCount > 0 || options.threadCount > 0)
	{
		const int sphereCount = options.sphereCount > 0 ? options.sphereCount : 10000;
		const int threadCount = options.threadCount > 0 ? options.threadCount : hardwareThreads;
		scenarios.push_back({ sphereCount, threadCount });
	}
	else
	{
		// how the step time grows with the number of spheres
		for (int sphereCount : { 1000, 2500, 5000, 10000, 15000, 20000 })
		{
			scenarios.push_back({ sphereCount, hardwareThreads });
		}

		// how the step time scales with threads, at the default scene size
		for (int threadCount : { 1, 2, 4, 8, 12, 16 })
		{
			if (threadCount < hardwareThreads)
			{
				scenarios.push_back({ 10000, threadCount });
			}
		}
	}

	std::vector<ScenarioResult> results;
	for (int run = 1; run <= options.runs; run++)
	{
		for (const Scenario& scenario : scenarios)
		{
			results.push_back(RunScenario(scenario, options, run));
			PrintResult(results.back());
		}
	}

	if (!WriteResults(options.outputFile, results))
	{
		std::cerr << "Failed to write " << options.outputFile << "\n";
		return 1;
	}

	std::cout << "Results written to " << options.outputFile << "\n";
	return 0;
}
