#pragma once
#include <string>
#include <memory>
#include <chrono>
#include <map>
#include <vector>

using namespace std::chrono;

class ProfileNode
{
public:
	ProfileNode(std::string name, ProfileNode* parent = nullptr);

	void Start();
	void End();
	void Reset();

	ProfileNode* GetParent() const { return m_parent; }
	std::string GetName() const { return m_name; }
	double GetTotalTime() const { return m_totalTime; }

public:
	std::map<std::string, std::unique_ptr<ProfileNode>> children;

private:
	std::string m_name;
	double m_totalTime;
	ProfileNode* m_parent;
	high_resolution_clock::time_point m_startTime;
};

class Profiler
{
public:
	Profiler(Profiler& other) = delete;
	void operator=(const Profiler&) = delete;

	static Profiler* Get();

	void Start(const std::string& name);
	void End();
	void SaveState();
	void WriteState(std::string fileName);
	void Reset();

	ProfileNode* GetRoot() const { return m_root.get(); }

private:
	Profiler();

	static Profiler* m_instance;

private:
	std::unique_ptr<ProfileNode> m_root;
	ProfileNode* m_current = nullptr;
	std::vector<std::vector<double>> m_states;
	std::vector<std::string> m_headers;
};

#define PROFILE_START(name) Profiler::Get()->Start(name)
#define PROFILE_END() Profiler::Get()->End()