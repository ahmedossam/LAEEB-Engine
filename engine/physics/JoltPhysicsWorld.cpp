#include "JoltPhysicsWorld.h"
#include "engine/scene/Components.h"
#include "engine/core/Log.h"

#ifdef LAEEB_ENABLE_JOLT
#include <Jolt/Jolt.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Collision/RayCast.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Body/BodyActivationListener.h>
#endif

#include <gtc/quaternion.hpp>
#include <thread>
#include <unordered_map>

namespace LAEEB {

#ifdef LAEEB_ENABLE_JOLT
    namespace Layers {
        static constexpr JPH::ObjectLayer NON_MOVING = 0;
        static constexpr JPH::ObjectLayer MOVING     = 1;
        static constexpr JPH::ObjectLayer NUM_LAYERS = 2;
    }

    namespace BroadPhaseLayers {
        static constexpr JPH::BroadPhaseLayer NON_MOVING(0);
        static constexpr JPH::BroadPhaseLayer MOVING(1);
        static constexpr JPH::uint NUM_LAYERS(2);
    }

    class ObjectLayerPairFilterImpl final : public JPH::ObjectLayerPairFilter {
    public:
        bool ShouldCollide(JPH::ObjectLayer inObject1, JPH::ObjectLayer inObject2) const override {
            switch (inObject1) {
                case Layers::NON_MOVING: return inObject2 == Layers::MOVING;
                case Layers::MOVING:     return true;
                default:                 return false;
            }
        }
    };

    class BPLayerInterfaceImpl final : public JPH::BroadPhaseLayerInterface {
    public:
        BPLayerInterfaceImpl() {
            m_Map[Layers::NON_MOVING] = BroadPhaseLayers::NON_MOVING;
            m_Map[Layers::MOVING]     = BroadPhaseLayers::MOVING;
        }
        JPH::uint GetNumBroadPhaseLayers() const override { return BroadPhaseLayers::NUM_LAYERS; }
        JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer inLayer) const override { return m_Map[inLayer]; }
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
        const char* GetBroadPhaseLayerName(JPH::BroadPhaseLayer inLayer) const override {
            switch (static_cast<JPH::BroadPhaseLayer::Type>(inLayer)) {
                case 0: return "NON_MOVING";
                case 1: return "MOVING";
                default: return "INVALID";
            }
        }
#endif
    private:
        JPH::BroadPhaseLayer m_Map[Layers::NUM_LAYERS];
    };

    class ObjectVsBroadPhaseLayerFilterImpl final : public JPH::ObjectVsBroadPhaseLayerFilter {
    public:
        bool ShouldCollide(JPH::ObjectLayer inLayer1, JPH::BroadPhaseLayer inLayer2) const override {
            switch (inLayer1) {
                case Layers::NON_MOVING: return inLayer2 == BroadPhaseLayers::MOVING;
                case Layers::MOVING:     return true;
                default:                 return false;
            }
        }
    };

    struct JoltPhysicsWorld::Impl {
        std::unique_ptr<JPH::TempAllocatorImpl>   TempAllocator;
        std::unique_ptr<JPH::JobSystemThreadPool> JobSystem;
        BPLayerInterfaceImpl                      BPLayerInterface;
        ObjectVsBroadPhaseLayerFilterImpl         ObjVsBPFilter;
        ObjectLayerPairFilterImpl                 ObjVsObjFilter;
        JPH::PhysicsSystem                        PhysicsSystem;
        JPH::BodyID                               FloorBodyID;
        std::unordered_map<EntityID, JPH::BodyID> EntityBodies;
    };

    static bool s_JoltGlobalRegistered = false;

    JoltPhysicsWorld::JoltPhysicsWorld() : m_Impl(std::make_unique<Impl>()) {
        if (!s_JoltGlobalRegistered) {
            JPH::RegisterDefaultAllocator();
            JPH::Factory::sInstance = new JPH::Factory();
            JPH::RegisterTypes();
            s_JoltGlobalRegistered = true;
        }

        m_Impl->TempAllocator = std::make_unique<JPH::TempAllocatorImpl>(10 * 1024 * 1024);
        int threads = std::max(1, static_cast<int>(std::thread::hardware_concurrency()) - 1);
        m_Impl->JobSystem = std::make_unique<JPH::JobSystemThreadPool>(JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers, threads);

        constexpr JPH::uint cMaxBodies             = 2048;
        constexpr JPH::uint cNumBodyMutexes        = 0;
        constexpr JPH::uint cMaxBodyPairs          = 2048;
        constexpr JPH::uint cMaxContactConstraints = 2048;

        m_Impl->PhysicsSystem.Init(
            cMaxBodies, cNumBodyMutexes, cMaxBodyPairs, cMaxContactConstraints,
            m_Impl->BPLayerInterface, m_Impl->ObjVsBPFilter, m_Impl->ObjVsObjFilter
        );
        m_Impl->PhysicsSystem.SetGravity(JPH::Vec3(0.0f, -9.81f, 0.0f));

        Reset();
        m_Initialized = true;
        LAEEB_LOG_INFO("JoltPhysicsWorld initialized (", threads, " worker threads, multi-core rigid body solver active).");
    }

    JoltPhysicsWorld::~JoltPhysicsWorld() {
        if (m_Initialized && m_Impl) {
            auto& bi = m_Impl->PhysicsSystem.GetBodyInterface();
            for (auto& [id, bodyID] : m_Impl->EntityBodies) {
                if (!bodyID.IsInvalid()) {
                    bi.RemoveBody(bodyID);
                    bi.DestroyBody(bodyID);
                }
            }
            if (!m_Impl->FloorBodyID.IsInvalid()) {
                bi.RemoveBody(m_Impl->FloorBodyID);
                bi.DestroyBody(m_Impl->FloorBodyID);
            }
        }
    }

    void JoltPhysicsWorld::Reset() {
        auto& bi = m_Impl->PhysicsSystem.GetBodyInterface();
        for (auto& [id, bodyID] : m_Impl->EntityBodies) {
            if (!bodyID.IsInvalid()) {
                bi.RemoveBody(bodyID);
                bi.DestroyBody(bodyID);
            }
        }
        m_Impl->EntityBodies.clear();

        if (!m_Impl->FloorBodyID.IsInvalid()) {
            bi.RemoveBody(m_Impl->FloorBodyID);
            bi.DestroyBody(m_Impl->FloorBodyID);
        }

        // Static Ground Floor (top surface at y = 0.0)
        JPH::BoxShapeSettings floorShape(JPH::Vec3(50.0f, 1.0f, 50.0f));
        JPH::BodyCreationSettings floorSettings(
            floorShape.Create().Get(),
            JPH::RVec3(0.0, -1.0, 0.0),
            JPH::Quat::sIdentity(),
            JPH::EMotionType::Static,
            Layers::NON_MOVING
        );
        floorSettings.mFriction    = 0.7f;
        floorSettings.mRestitution = 0.2f;
        m_Impl->FloorBodyID = bi.CreateAndAddBody(floorSettings, JPH::EActivation::DontActivate);
    }

    void JoltPhysicsWorld::Step(float dt, Scene& scene) {
        if (!m_Initialized) return;

        auto& bi  = m_Impl->PhysicsSystem.GetBodyInterface();
        auto& reg = scene.GetRegistry();

        // Ensure every ECS entity with RigidBodyComponent has a matching Jolt body
        if (auto* rbPool = reg.GetPool<RigidBodyComponent>()) {
            for (auto& [id, rb] : *rbPool) {
                if (!reg.Has<TransformComponent>(id)) continue;
                if (m_Impl->EntityBodies.find(id) == m_Impl->EntityBodies.end()) {
                    const auto& tc = reg.Get<TransformComponent>(id);
                    glm::quat q(glm::radians(tc.Rotation));
                    JPH::Quat jq(q.x, q.y, q.z, q.w);

                    bool isSphere = reg.Has<MeshRendererComponent>(id) && reg.Get<MeshRendererComponent>(id).MeshPath == "sphere";
                    JPH::ShapeRefC shape;
                    if (isSphere) {
                        float r = 0.5f * std::max({ tc.Scale.x, tc.Scale.y, tc.Scale.z });
                        shape = new JPH::SphereShape(std::max(r, 0.05f));
                    } else {
                        JPH::Vec3 halfExt(
                            std::max(tc.Scale.x * 0.5f, 0.05f),
                            std::max(tc.Scale.y * 0.5f, 0.05f),
                            std::max(tc.Scale.z * 0.5f, 0.05f)
                        );
                        shape = new JPH::BoxShape(halfExt);
                    }

                    JPH::EMotionType mType = rb.IsKinematic ? JPH::EMotionType::Static : JPH::EMotionType::Dynamic;
                    JPH::ObjectLayer layer = rb.IsKinematic ? Layers::NON_MOVING : Layers::MOVING;

                    JPH::BodyCreationSettings bcs(
                        shape,
                        JPH::RVec3(tc.Translation.x, tc.Translation.y, tc.Translation.z),
                        jq, mType, layer
                    );
                    bcs.mFriction    = 0.6f;
                    bcs.mRestitution = 0.35f;
                    bcs.mLinearVelocity = JPH::Vec3(rb.Velocity.x, rb.Velocity.y, rb.Velocity.z);

                    JPH::BodyID bodyID = bi.CreateAndAddBody(bcs, rb.IsKinematic ? JPH::EActivation::DontActivate : JPH::EActivation::Activate);
                    m_Impl->EntityBodies[id] = bodyID;
                }
            }
        }

        // Advance Jolt multi-core simulation
        m_Impl->PhysicsSystem.Update(dt, 1, m_Impl->TempAllocator.get(), m_Impl->JobSystem.get());

        // Write simulated Jolt transforms back to ECS
        for (auto it = m_Impl->EntityBodies.begin(); it != m_Impl->EntityBodies.end(); ) {
            EntityID id = it->first;
            JPH::BodyID bodyID = it->second;
            if (!reg.Has<RigidBodyComponent>(id) || !reg.Has<TransformComponent>(id)) {
                bi.RemoveBody(bodyID);
                bi.DestroyBody(bodyID);
                it = m_Impl->EntityBodies.erase(it);
                continue;
            }

            if (!reg.Get<RigidBodyComponent>(id).IsKinematic) {
                JPH::RVec3 pos = bi.GetCenterOfMassPosition(bodyID);
                JPH::Quat  rot = bi.GetRotation(bodyID);
                JPH::Vec3  vel = bi.GetLinearVelocity(bodyID);

                auto& tc = reg.Get<TransformComponent>(id);
                tc.Translation = { static_cast<float>(pos.GetX()), static_cast<float>(pos.GetY()), static_cast<float>(pos.GetZ()) };
                glm::quat gq(rot.GetW(), rot.GetX(), rot.GetY(), rot.GetZ());
                tc.Rotation = glm::degrees(glm::eulerAngles(gq));

                reg.Get<RigidBodyComponent>(id).Velocity = { vel.GetX(), vel.GetY(), vel.GetZ() };
            }
            ++it;
        }
    }

    float JoltPhysicsWorld::RaycastGroundHeight(float x, float z, float startY) const {
        if (!m_Initialized) return 0.0f;
        JPH::RRayCast ray(JPH::RVec3(x, startY, z), JPH::Vec3(0.0f, -20.0f, 0.0f));
        JPH::RayCastResult hit;
        if (m_Impl->PhysicsSystem.GetNarrowPhaseQuery().CastRay(ray, hit)) {
            JPH::RVec3 hitPos = ray.GetPointOnRay(hit.mFraction);
            return static_cast<float>(hitPos.GetY());
        }
        return 0.0f;
    }

    void JoltPhysicsWorld::ApplyImpulse(EntityID entity, const glm::vec3& impulse) {
        if (!m_Initialized) return;
        auto it = m_Impl->EntityBodies.find(entity);
        if (it != m_Impl->EntityBodies.end()) {
            m_Impl->PhysicsSystem.GetBodyInterface().AddImpulse(
                it->second, JPH::Vec3(impulse.x, impulse.y, impulse.z)
            );
        }
    }

    uint32_t JoltPhysicsWorld::GetBodyCount() const {
        return m_Impl ? static_cast<uint32_t>(m_Impl->EntityBodies.size()) : 0u;
    }

#else
    struct JoltPhysicsWorld::Impl {};
    JoltPhysicsWorld::JoltPhysicsWorld() : m_Impl(std::make_unique<Impl>()) {}
    JoltPhysicsWorld::~JoltPhysicsWorld() = default;
    void JoltPhysicsWorld::Reset() {}
    void JoltPhysicsWorld::Step(float, Scene&) {}
    float JoltPhysicsWorld::RaycastGroundHeight(float, float, float) const { return 0.0f; }
    void JoltPhysicsWorld::ApplyImpulse(EntityID, const glm::vec3&) {}
    uint32_t JoltPhysicsWorld::GetBodyCount() const { return 0u; }
#endif

} // namespace LAEEB
