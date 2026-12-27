#include "kernel/kernel.h"
#include <cassert>
#include <cstdio>

// Standalone dispatcher test. No title, logger or guest threads are running.
void logx::Write(logx::Level, const char*, ...) {}
namespace kernel {
uint8_t* g_base = nullptr;
Thread* Current() { return nullptr; }
ThreadRef CurrentRef() { return {}; }
void LogGuestStack(PPCContext&, int) {}
void SuspendPoint() { std::abort(); }
bool RunApcs(Thread&) { std::abort(); }
uint64_t CallGuest(PPCContext&, uint32_t, const uint32_t*, size_t) { std::abort(); }
void StartHostThread(const char*, std::function<void(PPCContext&)>) { std::abort(); }
void QueueApc(Thread&, uint32_t, uint32_t, uint32_t, uint32_t) { std::abort(); }
}

using namespace kernel;

struct TestEvent : Object {
    TestEvent() : Object(ObjType::Event) {}
    ~TestEvent() override { mem::FreeSystem(guest); }
};

int main() {
    assert(mem::Init());
    g_base = mem::Base();
    auto create = [] {
        auto event = std::make_shared<TestEvent>();
        uint32_t addr = mem::AllocSystem(16);
        assert(addr);
        Bind(event, addr, true);
        return NewHandle(event);
    };
    auto a = create();
    auto b = DuplicateHandle(a);
    auto ref = FromHandle(a);
    auto addr = ref->guest;
    std::weak_ptr<Object> weak = ref;
    assert(CloseHandle(a) && !CloseHandle(a));
    assert(FromPointer(addr) == FromHandle(b));
    PinObject(addr);
    PinObject(addr);
    assert(CloseHandle(b));
    ref.reset();
    UnpinObject(addr);
    assert(!weak.expired());
    auto waiter = FromPointer(addr);
    UnpinObject(addr);
    assert(!weak.expired());
    waiter.reset();
    assert(weak.expired());

    // Cumulative allocation of 32 MiB through a 16 MiB guest pool.
    for (int n = 0; n < 2097152; ++n) {
        auto h = create();
        assert(FromHandle(h)->guest == addr);
        assert(CloseHandle(h));
    }
    auto local = std::make_shared<Object>(ObjType::Event);
    auto guest = mem::AllocSystem(16);
    Bind(local, guest);
    weak = local;
    local.reset();
    assert(!weak.expired() && FromPointer(guest) == weak.lock());
    std::puts("2,097,152 allocations, handle duplication, pins, waiters and guest retention passed.");
}
