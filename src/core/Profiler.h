#pragma once
#include <string>
#include <memory>
#include <chrono>
#include <map>
#include <vector>

class ProfileNode
{
public:
	ProfileNode(std::string name, ProfileNode* parent, size_t index);

	void Start();
	void End();

	// clears the time measured so far this frame
	void Reset();

	// stores this frame's time as the last completed frame
	void FinishFrame();

	ProfileNode* GetParent() const { return m_parent; }
	const std::string& GetName() const { return m_name; }
	size_t GetIndex() const { return m_index; }

	// the time from the last completed frame, so it is never partway through being measured
	double GetTime() const { return m_lastFrameTime; }

public:
	std::map<std::string, std::unique_ptr<ProfileNode>> children;

private:
	std::string m_name;
	ProfileNode* m_parent;
	size_t m_index;
	double m_currentTime;
	double m_lastFrameTime;
	std::chrono::steady_clock::time_point m_startTime;
};

class Profiler
{
public:
	Profiler(Profiler& other) = delete;
	void operator=(const Profiler&) = delete;

	static Profiler& Get();

	void BeginFrame();
	void EndFrame();

	void Start(const std::string& name);
	void End();

	// removes every node and recorded frame
	void Clear();

	// recording mode writes all recorded data to a csv
	void SetRecording(bool recording);
	bool IsRecording() const { return m_recording; }
	const std::vector<std::vector<double>>& GetRecordedFrames() const { return m_recordedFrames; }

	// the full path of each node
	std::vector<std::string> GetNodePaths() const;
	bool WriteCSV(const std::string& fileName) const;

	ProfileNode* GetRoot() const { return m_root.get(); }

private:
	Profiler();

private:
	std::unique_ptr<ProfileNode> m_root;
	ProfileNode* m_current = nullptr;
	std::vector<ProfileNode*> m_nodes;
	bool m_frameOpen = false;
	bool m_recording = false;
	std::vector<std::vector<double>> m_recordedFrames;
};

// raii profiling so that it marks the end time once it goes out of scope
class ProfileScope
{
public:
	ProfileScope(const std::string& name) { Profiler::Get().Start(name); }
	~ProfileScope() { Profiler::Get().End(); }

	ProfileScope(const ProfileScope&) = delete;
	ProfileScope& operator=(const ProfileScope&) = delete;
};

#define PROFILE_CONCAT_INNER(a, b) a##b
#define PROFILE_CONCAT(a, b) PROFILE_CONCAT_INNER(a, b)
#define PROFILE_SCOPE(name) ProfileScope PROFILE_CONCAT(profileScope, __LINE__)(name)
