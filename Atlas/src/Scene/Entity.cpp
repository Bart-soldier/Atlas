#include "Atlas/src/atlaspch.h"

#include "Atlas/src/Scene/Entity.h"

namespace Atlas
{
	Entity::Entity(entt::entity handle, Scene* scene)
		: m_EntityHandle(handle), m_Scene(scene)
	{
	}

	void Entity::SetParentUUID(UUID parentUUID)
	{
		auto& currentParentUUID = GetComponent<HierarchyComponent>().ParentID;

		if (currentParentUUID == parentUUID)
		{
			return;
		}

		if (currentParentUUID)
		{
			m_Scene->GetEntity(currentParentUUID)->GetComponent<HierarchyComponent>().DirectChildrenUUIDs.erase(GetUUID());
		}

		if (parentUUID)
		{
			m_Scene->GetEntity(parentUUID)->GetComponent<HierarchyComponent>().DirectChildrenUUIDs.insert(GetUUID());
		}

		currentParentUUID = parentUUID;
	}

	std::vector<Entity*> Entity::GetDirectChildren()
	{
		const auto& directChildrenUUIDs = GetComponent<HierarchyComponent>().DirectChildrenUUIDs;
		
		std::vector<Entity*> directChildren;
		directChildren.reserve(directChildrenUUIDs.size());

		for (const auto& childUUID : directChildrenUUIDs)
		{
			directChildren.emplace_back(m_Scene->GetEntity(childUUID));
		}

		return directChildren;
	}

	std::vector<Entity*> Entity::GetAllChildren()
	{
		std::vector<Entity*> allChildren;
		const std::vector<Entity*> directChildren = GetDirectChildren();

		size_t childrenNb = directChildren.size();

		if (childrenNb > 0)
		{
			allChildren.reserve(childrenNb);

			for (Entity* child : directChildren)
			{
				std::vector<Entity*> allChildDescendants = child->GetAllChildren();
				if (allChildDescendants.size() > 0)
				{
					allChildren.insert(allChildren.end(), allChildDescendants.begin(), allChildDescendants.end());
				}
				allChildren.push_back(child);
			}
		}

		return allChildren;
	}

	void Entity::SetActive(bool active)
	{
		auto& activeComponent = GetComponent<ActiveComponent>();
		activeComponent.Active = active;

		auto& hierarchyComponent = GetComponent<HierarchyComponent>();

		bool updateActiveInHierarchy = true;

		if (hierarchyComponent.ParentID)
		{
			Entity* parent = m_Scene->GetEntity(hierarchyComponent.ParentID);

			updateActiveInHierarchy = parent->GetComponent<ActiveComponent>().ActiveInHierarchy;
		}

		if (updateActiveInHierarchy)
		{
			activeComponent.ActiveInHierarchy = active;
			std::vector<UUID> bfsQueue(
				hierarchyComponent.DirectChildrenUUIDs.begin(),
				hierarchyComponent.DirectChildrenUUIDs.end()
			);

			for (size_t i = 0; i < bfsQueue.size(); ++i)
			{
				Entity* child = m_Scene->GetEntity(bfsQueue[i]);
				auto& childActiveComponent = child->GetComponent<ActiveComponent>();

				if (childActiveComponent.Active)
				{
					childActiveComponent.ActiveInHierarchy = active;
					const auto& childHierarchy = child->GetComponent<HierarchyComponent>();

					bfsQueue.insert(
						bfsQueue.end(),
						childHierarchy.DirectChildrenUUIDs.begin(),
						childHierarchy.DirectChildrenUUIDs.end()
					);
				}
			}
		}
	}
}