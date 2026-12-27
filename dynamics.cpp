#include "dynamics.hpp"
#include <Jolt/Jolt.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/JobSystemSingleThreaded.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <cmath>
#include <memory>
namespace freight {
using namespace JPH;
struct Layers final : BroadPhaseLayerInterface,
                      ObjectVsBroadPhaseLayerFilter,
                      ObjectLayerPairFilter {
  uint GetNumBroadPhaseLayers() const override { return 2; }
  BroadPhaseLayer GetBroadPhaseLayer(ObjectLayer l) const override {
    return BroadPhaseLayer((uint8)l);
  }
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
  const char *GetBroadPhaseLayerName(BroadPhaseLayer l) const override {
    return l.GetValue() ? "cargo" : "station";
  }
#endif
  bool ShouldCollide(ObjectLayer a, BroadPhaseLayer b) const override {
    return a || b.GetValue();
  }
  bool ShouldCollide(ObjectLayer a, ObjectLayer b) const override {
    return a || b;
  }
};
Vec3 native(Vec v) { return Vec3(v.x, v.y, v.z); }
Vec pack(Vec3 v) { return {v.GetX(), v.GetY(), v.GetZ()}; }
struct Library {
  Library() {
    RegisterDefaultAllocator();
    Factory::sInstance = new Factory;
    RegisterTypes();
  }
  ~Library() {
    UnregisterTypes();
    delete Factory::sInstance;
    Factory::sInstance = nullptr;
  }
};
struct World {
  Layers layers;
  TempAllocatorImpl temp{8 * 1024 * 1024};
  JobSystemSingleThreaded jobs{512};
  PhysicsSystem physics;
  BodyID ids[count];
  float accumulator = 0;
  World() {
    physics.Init(128, 0, 512, 256, layers, layers, layers);
    auto &bi = physics.GetBodyInterface();
    auto fixed = [&](Vec p, Vec half) {
      BodyCreationSettings cfg(new BoxShape(native(half), .01f), native(p),
                               Quat::sIdentity(), EMotionType::Static, 0);
      bi.CreateAndAddBody(cfg, EActivation::DontActivate);
    };
    fixed({-13, 2.8, 26}, {6, .2, 6});
    fixed({-13, 8.2, 26}, {6, .2, 6});
    fixed({-19.2, 5.5, 26}, {.2, 2.5, 6});
    fixed({-6.8, 5.5, 26}, {.2, 2.5, 6});
    fixed({-13, 5.5, 19.8}, {6, 2.5, .2});
    fixed({-13, 5.5, 32.2}, {6, 2.5, .2});
    fixed({-14, 5.5, 26}, {.54, 2.5, .54});
    fixed({-17, 3.025, 28}, {1.1, .025, 1.1});
    for (int i = 0; i < count; i++) {
      BodyCreationSettings cfg(new BoxShape(Vec3::sReplicate(radius)),
                               Vec3(0, float(i), 0), Quat::sIdentity(),
                               EMotionType::Dynamic, 1);
      cfg.mFriction = .72f;
      cfg.mRestitution = .09f;
      cfg.mOverrideMassProperties = EOverrideMassProperties::CalculateInertia;
      cfg.mMassPropertiesOverride.mMass = 9;
      cfg.mMotionQuality = EMotionQuality::LinearCast;
      ids[i] = bi.CreateAndAddBody(cfg, EActivation::Activate);
    }
  }
};
World &world() {
  static Library api;
  static World w;
  return w;
}
void reset(const Cargo &c) {
  auto &w = world();
  w.accumulator = 0;
  auto &bi = w.physics.GetBodyInterface();
  for (int i = 0; i < count; i++) {
    auto &t = c[i];
    auto q = t.q;
    bi.SetPositionRotationAndVelocity(w.ids[i], native(t.p),
                                      Quat(q[0], q[1], q[2], q[3]).Normalized(),
                                      native(t.velocity), native(t.spin));
    bi.ActivateBody(w.ids[i]);
  }
}
void impulse(int i, Vec force, Vec point) {
  auto &w = world();
  w.physics.GetBodyInterface().AddImpulse(w.ids[i], native(force),
                                          native(point));
}
void step(Cargo &c, float dt, int held, Vec destination) {
  auto &w = world();
  auto &bi = w.physics.GetBodyInterface();
  constexpr float tick = 1.f / 90;
  w.accumulator += dt;
  while (w.accumulator >= tick) {
    w.accumulator -= tick;
    if (held >= 0) {
      auto id = w.ids[held];
      auto velocity = (native(destination) - bi.GetPosition(id)) * 12;
      if (velocity.LengthSq() > 81)
        velocity = velocity.Normalized() * 9;
      bi.SetLinearAndAngularVelocity(id, velocity, Vec3::sZero());
    }
    w.physics.Update(tick, 1, &w.temp, &w.jobs);
  }
  for (int i = 0; i < count; i++) {
    auto &t = c[i];
    auto id = w.ids[i];
    t.p = pack(bi.GetPosition(id));
    auto q = bi.GetRotation(id);
    t.q[0] = q.GetX();
    t.q[1] = q.GetY();
    t.q[2] = q.GetZ();
    t.q[3] = q.GetW();
    t.velocity = pack(bi.GetLinearVelocity(id));
    t.spin = pack(bi.GetAngularVelocity(id));
  }
}
bool loaded(const Cargo &c, int held) {
  for (int i = 0; i < count; i++) {
    auto p = c[i].p;
    if (i != held && std::abs(p.x - plate.x) < 1 &&
        std::abs(p.z - plate.z) < 1 && p.y < 3.77f &&
        native(c[i].velocity).LengthSq() < .25f)
      return true;
  }
  return false;
}
} // namespace freight
