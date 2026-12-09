#pragma once

#include <vector>

#include <EbbGlow/Utils/Arena.h>
#include <EbbGlow/Core/ECS.h>
#include <EbbGlow/Core/Message.h>

namespace ebbglow::core
{
	namespace DrawPriority
	{
		using Type = uint16_t;
	};
	
	using DrawPriorityT = DrawPriority::Type;

	struct LayerItem
	{
		DrawBase* pkt;
		DrawPriorityT priority;
	};

	class Layer
	{
	private:
		utils::Arena<DrawBase> arena;
		std::vector<LayerItem> drawArr;

	public:
		Layer() = default;

		template<typename T, typename... Args>
		T* create(DrawPriorityT priority, Args&&... args)
		{
			auto* p = arena.create<T>(std::forward<Args>(args)...);
			drawArr.push_back({ p, priority });
			return p;
		}

		void draw()
		{
			for (auto& pktRef : drawArr)
			{
				pktRef.pkt->draw();
			}
		}

		void clear() noexcept
		{
			drawArr.clear();
			arena.reset();
		}

		auto begin() noexcept { return drawArr.begin(); }
		auto end() noexcept { return drawArr.end(); }
		void sort() noexcept
		{
			std::sort(drawArr.begin(), drawArr.end(), [](const LayerItem& a, const LayerItem& b) { return a.priority < b.priority; });
		}
	};

	class AddBufferBase
	{
	protected:
		ComponentPoolBase* pool0;
		ComponentPoolBase* pool1;
	public:
		AddBufferBase(ComponentPoolBase* pool0, ComponentPoolBase* pool1) : pool0(pool0), pool1(pool1) {}
		virtual ~AddBufferBase() = default;
		virtual void addToPool() = 0;
		virtual void deleteUnit(core::entity id) = 0;
	};

	template<typename T>
	class AddBuffer : public AddBufferBase
	{
	private:
		std::vector<std::pair<entity, T>> buffer;

		friend class World2D;

	public:
		AddBuffer(ComponentPoolBase* pool0, ComponentPoolBase* pool1) : AddBufferBase(pool0, pool1) {}
		template<typename U>
		void addBuffer(entity id, U&& data)
		{
			buffer.emplace_back(id, std::forward<U>(data));
		}

		void addToPool() override
		{
			ComponentPool<T>* p0 = static_cast<ComponentPool<T>*>(pool0);
			ComponentPool<T>* p1 = static_cast<ComponentPool<T>*>(pool1);
			for (auto& [id, data] : buffer)
			{
				p0->add(id, data);
				p1->add(id, std::move(data));
			}
			buffer.clear();
		}

		void deleteUnit(core::entity id) override
		{
			buffer.erase(std::remove_if(buffer.begin(), buffer.end(), [id](const std::pair<entity, T>& dat) {return dat.first == id; }), buffer.end());
		}
	};

	namespace SystemPriority
	{
		using Type = uint16_t;

		constexpr Type Highest = 0;
		constexpr Type High = 2000;
		constexpr Type Normal = 20000;
		constexpr Type Low = 40000;
		constexpr Type Lowest = 65535;
	};

	using SystemPriorityT = SystemPriority::Type;

	enum class SystemExecutionPolicies
	{
		Sequential,
		Detached,
	};

	struct SystemItem
	{
		std::unique_ptr<SystemBase> system;
		SystemPriorityT priority = 0;
		SystemExecutionPolicies executionPolicy = SystemExecutionPolicies::Sequential;
		SystemItem() = default;
		SystemItem(std::unique_ptr<SystemBase> sys, SystemPriorityT prio, SystemExecutionPolicies policy)
			: system(std::move(sys)), priority(prio), executionPolicy(policy) {
		}
	};
}