#include "Profiler.h"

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
