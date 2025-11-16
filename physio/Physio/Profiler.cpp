#include "Profiler.h"
#include <queue>
#include <fstream>

Profiler* Profiler::m_instance = nullptr;

Profiler* Profiler::Get()
{
	if (m_instance == nullptr)
	{
		m_instance = new Profiler();
	}

	return m_instance;
}

void Profiler::Start(const std::string& name)
{
	if (m_root == nullptr)
	{
		m_root = std::make_unique<ProfileNode>("Frame", nullptr);
		m_current = m_root.get();
	}

	if (m_current->children.find(name) == m_current->children.end())
	{
		m_current->children[name] = std::make_unique<ProfileNode>(name, m_current);
	}

	m_current = m_current->children[name].get();
	m_current->Start();
}

void Profiler::End()
{
	if (m_current != nullptr)
	{
		m_current->End();
		if (m_current->GetParent() != nullptr)
		{
			m_current = m_current->GetParent();
		}
	}
}

void Profiler::SaveState()
{
	if (m_root == nullptr) return;

	// dfs through the tree and write states to m_states vector
	std::queue<ProfileNode*> queue;
	std::vector<double> state;

	queue.push(m_root.get());

	while (!queue.empty())
	{
		ProfileNode* current = queue.front();
		queue.pop();

		for (auto& pair : current->children)
		{
			queue.push(pair.second.get());
		}

		state.push_back(current->GetTotalTime());
	}

	m_states.push_back(state);
}

void Profiler::WriteState(std::string fileName)
{
	std::ofstream StateFile(fileName);
	std::queue<ProfileNode*> queue;
	std::vector<std::string> names;

	queue.push(m_root.get());

	while (!queue.empty())
	{
		ProfileNode* current = queue.front();
		queue.pop();

		for (auto& pair : current->children)
		{
			queue.push(pair.second.get());
		}

		names.push_back(current->GetName());
	}

	std::string firstLine;
	for (auto& name : names)
	{
		firstLine += name + ",";
	}
	StateFile << firstLine << std::endl;

	for (auto& state : m_states)
	{
		std::string line;

		for (int i = 0; i < state.size(); i++)
		{
			line += std::to_string(state[i]);
			if (i != state.size() - 1)
			{
				line += ",";
			}
		}

		StateFile << line << std::endl;
	}

	StateFile.close();
}

void Profiler::Reset()
{
	if (m_root != nullptr)
	{
		m_root->Reset();
	}
}

Profiler::Profiler()
{

}

ProfileNode::ProfileNode(std::string name, ProfileNode* parent)
{
	m_name = name;
	m_parent = parent;
	m_totalTime = 0.0;
}

void ProfileNode::Start()
{
	m_startTime = high_resolution_clock::now();
}

void ProfileNode::End()
{
	auto endTime = high_resolution_clock::now();
	m_totalTime += std::chrono::duration<double, std::milli>(endTime - m_startTime).count();
}

void ProfileNode::Reset()
{
	m_totalTime = 0.0;

	for (auto& pair : children)
	{
		pair.second->Reset();
	}
}
