#pragma once

#include <cstdint>
#include <vector>
#include <unordered_map>
#include <typeindex>
#include <memory>
#include <cassert>

namespace LAEEB {

    using EntityID = uint32_t;
    constexpr EntityID NullEntity = 0;

    class IComponentPool {
    public:
        virtual ~IComponentPool() = default;
        virtual void Remove(EntityID entity) = 0;
        virtual bool Has(EntityID entity) const = 0;
    };

    template<typename T>
    class ComponentPool : public IComponentPool {
    public:
        template<typename... Args>
        T& Emplace(EntityID entity, Args&&... args) {
            m_Data[entity] = T(std::forward<Args>(args)...);
            return m_Data[entity];
        }

        T& Get(EntityID entity) {
            assert(Has(entity) && "Entity does not have component!");
            return m_Data[entity];
        }

        const T& Get(EntityID entity) const {
            assert(Has(entity) && "Entity does not have component!");
            return m_Data.at(entity);
        }

        bool Has(EntityID entity) const override {
            return m_Data.find(entity) != m_Data.end();
        }

        void Remove(EntityID entity) override {
            m_Data.erase(entity);
        }

        auto begin() { return m_Data.begin(); }
        auto end() { return m_Data.end(); }

    private:
        std::unordered_map<EntityID, T> m_Data;
    };

    class Registry {
    public:
        Registry() = default;

        EntityID Create() {
            return ++m_NextEntityID;
        }

        void Destroy(EntityID entity) {
            for (auto& [type, pool] : m_Pools) {
                pool->Remove(entity);
            }
        }

        void Clear() {
            m_Pools.clear();
            m_NextEntityID = 0;
        }

        template<typename T, typename... Args>
        T& Emplace(EntityID entity, Args&&... args) {
            return GetOrCreatePool<T>()->Emplace(entity, std::forward<Args>(args)...);
        }

        template<typename T>
        T& Get(EntityID entity) {
            return GetOrCreatePool<T>()->Get(entity);
        }

        template<typename T>
        const T& Get(EntityID entity) const {
            return const_cast<Registry*>(this)->GetOrCreatePool<T>()->Get(entity);
        }

        template<typename T>
        bool Has(EntityID entity) const {
            auto it = m_Pools.find(typeid(T));
            if (it == m_Pools.end()) return false;
            return it->second->Has(entity);
        }

        template<typename T>
        void Remove(EntityID entity) {
            auto it = m_Pools.find(typeid(T));
            if (it != m_Pools.end()) {
                it->second->Remove(entity);
            }
        }

        template<typename T>
        ComponentPool<T>* GetPool() {
            return GetOrCreatePool<T>();
        }

    private:
        template<typename T>
        ComponentPool<T>* GetOrCreatePool() {
            std::type_index type = typeid(T);
            if (m_Pools.find(type) == m_Pools.end()) {
                m_Pools[type] = std::make_unique<ComponentPool<T>>();
            }
            return static_cast<ComponentPool<T>*>(m_Pools[type].get());
        }

        EntityID m_NextEntityID = 0;
        std::unordered_map<std::type_index, std::unique_ptr<IComponentPool>> m_Pools;
    };

} // namespace LAEEB
