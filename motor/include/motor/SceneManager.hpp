#pragma once

#include <map>
#include <memory>
#include <string>
#include <utility>

namespace motor
{

// Stores and selects Game-defined Scenes without imposing a Scene base class
// or any Game-specific names, transitions, or lifecycle rules.
template <typename SceneType>
class SceneManager
{
public:
    using ScenePointer = std::shared_ptr<SceneType>;

    void changeScene(const std::string& name, ScenePointer scene,
                     bool disposeCurrent = false)
    {
        if (disposeCurrent && !m_currentName.empty())
        {
            m_scenes.erase(m_currentName);
        }

        m_currentName = name;
        if (m_scenes.find(name) == m_scenes.end() && scene)
        {
            m_scenes.emplace(name, std::move(scene));
        }
    }

    ScenePointer currentScene() const
    {
        return get(m_currentName);
    }

    ScenePointer get(const std::string& name) const
    {
        const auto found = m_scenes.find(name);
        return found == m_scenes.end() ? nullptr : found->second;
    }

    bool contains(const std::string& name) const
    {
        return m_scenes.find(name) != m_scenes.end();
    }

    bool erase(const std::string& name)
    {
        return m_scenes.erase(name) != 0;
    }

    const std::string& currentName() const
    {
        return m_currentName;
    }

private:
    std::map<std::string, ScenePointer> m_scenes;
    std::string m_currentName;
};

} // namespace motor
