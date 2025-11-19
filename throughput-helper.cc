#include "throughput-helper.h"
#include <vector>
#include <atomic>
#include <cstdint>
// Thread-safe counters so I can query bytes from anywhere without fuss.
namespace ns3 {
static std::vector<std::atomic<uint64_t>> *g_serverBytes = nullptr;
static size_t g_nservers = 0;
void InitServerCounters(size_t n) {
    if (g_serverBytes) delete g_serverBytes;
    g_serverBytes = new std::vector<std::atomic<uint64_t>>(n);
    g_nservers = n;
    for (size_t i=0;i<n;i++) { (*g_serverBytes)[i].store(0); }
}
void AddServerBytes(size_t serverId, uint64_t bytes) {
    if (g_serverBytes && serverId < g_serverBytes->size()) {
        (*g_serverBytes)[serverId].fetch_add(bytes);
    }
}
uint64_t GetServerBytes(size_t serverId) {
    if (g_serverBytes && serverId < g_serverBytes->size()) return (*g_serverBytes)[serverId].load();
    return 0;
}
size_t GetNumServers() { return g_nservers; }
} // ns3
