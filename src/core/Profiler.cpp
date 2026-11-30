#include "Profiler.h"
#include <fstream>

#include "TrackerMacros.h"

Profiler& Profiler::Get()
{
	static Profiler instance;
	return instance;
}

Profiler::Profiler()
{
	Clear();
}

void Profiler::BeginFrame()
{
	// end a still running frame
	if (m_frameOpen)
	{
		EndFrame();
	}

	m_root->Reset();
	m_current = m_root.get();
	m_root->Start();
	m_frameOpen = true;
}

void Profiler::EndFrame()
{
	if (!m_frameOpen) return;

	m_root->End();
	m_root->FinishFrame();
	m_current = m_root.get();
	m_frameOpen = false;

	m_intervalFrames++;
	const auto now = std::chrono::steady_clock::now();
	if (now - m_intervalStart >= kAverageInterval)
	{
		m_root->FinishInterval(m_intervalFrames);
		m_intervalStart = now;
		m_intervalFrames = 0;
	}

	if (m_recording)
	{
		std::vector<double> frame(m_nodes.size());
		for (ProfileNode* node : m_nodes)
		{
			frame[node->GetIndex()] = node->GetTime();
		}
		m_recordedFrames.push_back(std::move(frame));
	}
}

void Profiler::Start(const std::string& name)
{
	auto it = m_current->children.find(name);
	if (it == m_current->children.end())
	{
		auto node = std::make_unique<ProfileNode>(name, m_current, m_nodes.size());
		m_nodes.push_back(node.get());
		it = m_current->children.emplace(name, std::move(node)).first;
	}

	m_current = it->second.get();
	m_current->Start();
}

void Profiler::End()
{
	m_current->End();
	if (m_current->GetParent() != nullptr)
	{
		m_current = m_current->GetParent();
	}
}

void Profiler::Clear()
{
	m_nodes.clear();
	m_recordedFrames.clear();

	m_root = std::make_unique<ProfileNode>("Frame", nullptr, 0);
	m_nodes.push_back(m_root.get());
	m_current = m_root.get();
	m_frameOpen = false;
	m_intervalStart = std::chrono::steady_clock::now();
	m_intervalFrames = 0;
}

void Profiler::SetRecording(bool recording)
{
	if (recording && !m_recording)
	{
		m_recordedFrames.clear();
	}
	m_recording = recording;
}

std::vector<std::string> Profiler::GetNodePaths() const
{
	std::vector<std::string> paths;
	paths.reserve(m_nodes.size());

	for (ProfileNode* node : m_nodes)
	{
		std::string path = node->GetName();
		for (ProfileNode* parent = node->GetParent(); parent != nullptr; parent = parent->GetParent())
		{
			path = parent->GetName() + "/" + path;
		}
		paths.push_back(path);
	}

	return paths;
}

bool Profiler::WriteCSV(const std::string& fileName) const
{
	std::ofstream file(fileName);
	if (!file) return false;

	const std::vector<std::string> paths = GetNodePaths();
	for (size_t i = 0; i < paths.size(); i++)
	{
		file << paths[i] << (i + 1 < paths.size() ? "," : "\n");
	}

	for (const std::vector<double>& frame : m_recordedFrames)
	{
		for (size_t i = 0; i < paths.size(); i++)
		{
			file << (i < frame.size() ? frame[i] : 0.0) << (i + 1 < paths.size() ? "," : "\n");
		}
	}

	return true;
}

ProfileNode::ProfileNode(std::string name, ProfileNode* parent, size_t index)
{
	m_name = std::move(name);
	m_parent = parent;
	m_index = index;
	m_currentTime = 0.0;
	m_lastFrameTime = 0.0;
	m_intervalTime = 0.0;
	m_averageTime = 0.0;
}

void ProfileNode::Start()
{
	m_startTime = std::chrono::steady_clock::now();
}

void ProfileNode::End()
{
	auto endTime = std::chrono::steady_clock::now();
	m_currentTime += std::chrono::duration<double, std::milli>(endTime - m_startTime).count();
}

void ProfileNode::Reset()
{
	m_currentTime = 0.0;

	for (auto& pair : children)
	{
		pair.second->Reset();
	}
}

void ProfileNode::FinishFrame()
{
	m_lastFrameTime = m_currentTime;
	m_intervalTime += m_currentTime;

	for (auto& pair : children)
	{
		pair.second->FinishFrame();
	}
}

void ProfileNode::FinishInterval(int frameCount)
{
	m_averageTime = m_intervalTime / frameCount;
	m_intervalTime = 0.0;

	for (auto& pair : children)
	{
		pair.second->FinishInterval(frameCount);
	}
}
