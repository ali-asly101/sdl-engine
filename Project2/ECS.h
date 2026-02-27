#pragma once
#include <iostream>
#include <vector>
#include <memory>
#include <algorithm>
#include <bitset>
#include <array>
#include "Group.h"

class Component;
class Entity;

const std::size_t maxComponents = 32;

using ComponentID = std::size_t;

inline ComponentID getComponentTypeID()
{
	static ComponentID lastID = 0;
	return lastID++;
}

template <typename T> 
inline ComponentID getComponentTypeID() noexcept
{
	static ComponentID typeID = getComponentTypeID();
	return typeID;
}


using ComponentBitSet = std::bitset<maxComponents>;
using ComponentArray = std::array<Component*, maxComponents>;

class Component
{
public:
	Entity* entity;
	virtual void init() {}
	virtual void update() {}
	virtual void draw(float camX = 0, float camY = 0) {}
	virtual ~Component() {}
};

class Entity
{
public:
	Group group = groupMap;  // default group
	void setGroup(Group g) { group = g; }
	bool hasGroup(Group g) const { return group == g; }
	void update()
	{
		for (auto& c : components) c->update();
	}
	void draw(float camX = 0, float camY = 0)
	{
		for (auto& c : components) c->draw(camX, camY);
	}

	bool isActive() const { return active; }
	void destroy() { active = false; }

	template <typename T>
	bool hasComponent() const
	{
		return componentBitSet[getComponentTypeID<T>()];
	}

	template <typename T, typename... TArgs>
	T& addComponent(TArgs&&... mArgs)
	{
		T* c(new T(std::forward<TArgs>(mArgs)...));
		c->entity = this;
		c->init();
		std::unique_ptr<Component> uPtr{ c };
		components.emplace_back(std::move(uPtr));
		componentArray[getComponentTypeID<T>()] = c;
		componentBitSet[getComponentTypeID<T>()] = true;
		return *c;

	}

	template<typename T>
	T& getComponent()
	{
		Component* component = componentArray[getComponentTypeID<T>()];
		return static_cast<T&>(*component);
	}


private:
	bool active = true;
	std::vector<std::unique_ptr<Component>> components;

	ComponentArray componentArray;
	ComponentBitSet componentBitSet;
};


class Manager
{
public:
	void update()
	{
		for (auto& e: entities) e->update();
	}
	void draw()
	{
		for (auto& e : entities) e->draw();
	}
	void refresh()
	{
		entities.erase(std::remove_if(std::begin(entities), std::end(entities), [](const std::unique_ptr<Entity>& mEntity)
			{
				return !mEntity->isActive();
			}),
			std::end(entities)
		);
	}
	std::vector<Entity*> getGroup(Group group)
	{
		std::vector<Entity*> result;
		for (auto& e : entities)
			if (e->hasGroup(group))
				result.emplace_back(e.get());
		return result;
	}
	Entity& addEntity()
	{
		Entity* e = new Entity();
		std::unique_ptr<Entity> uPtr{ e };
		entities.emplace_back(std::move(uPtr));
		return *e;
	}
private:
	std::vector<std::unique_ptr<Entity>> entities;

};