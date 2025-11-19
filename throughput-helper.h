#ifndef THROUGHPUT_HELPER_H
#define THROUGHPUT_HELPER_H
#include <vector>
#include <atomic>
#include <cstdint>

/**
 * Small utility functions that keep track of per-server byte counters.
 * I separated them from the apps so I can reuse the data when plotting throughput.
 */
namespace ns3 {
void InitServerCounters(size_t n);
void AddServerBytes(size_t serverId, uint64_t bytes);
uint64_t GetServerBytes(size_t serverId);
size_t GetNumServers();
} // ns3
#endif // THROUGHPUT_HELPER_H
