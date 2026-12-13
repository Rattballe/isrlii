#pragma once
#include "config/Config.hpp"
#include "core/memory/Memory.hpp"
#include "core/engine/types/Vec3.hpp"
#include <chrono>
#include <mutex>
#include <vector>

struct HitMarker {
    Vec3_t pos;
    int damage;
    std::chrono::steady_clock::time_point timestamp;
};

class Engine {
public:
    ~Engine()                           = default;
    Engine(const Engine&)            = delete;
    Engine(Engine&&)                 = delete;
    Engine& operator=(const Engine&) = delete;
    Engine& operator=(Engine&&)      = delete;

   static bool Init();
   static ProcessModule GetClient();
   static ProcessModule GetEngine();
   static std::shared_ptr<pProcess> GetProcess(); // Refactor this so its easier to access
   static std::vector<HitMarker> GetHitMarkers();
private:
    Engine() {};

    static Engine& GetInstance()
    {
        static Engine i{};
        return i;
    }

    bool InitImpl();

    bool AwaitProcess();
    bool AwaitModules();

    void Thread();
    void TriggerbotThread();
    void AimbotThread();
    void SpinbotThread();
    void HitDetectThread();

private:
    std::shared_ptr<pProcess> process;
    ProcessModule client;
    ProcessModule engine;
};