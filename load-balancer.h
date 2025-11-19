#ifndef LOAD_BALANCER_H
#define LOAD_BALANCER_H

/**
 * This header keeps the public-facing story of the load-balancer application.
 * Think of it as my annotated checklist: which knobs can I tweak, which metrics
 * do I observe, and how does the app plug into the ns-3 runtime.
 */
#include "ns3/application.h"
#include "ns3/address.h"
#include "ns3/ptr.h"
#include "ns3/socket.h"
#include "ns3/nstime.h"
#include "stats-utils.h"
#include <vector>
#include <map>

namespace ns3 {

// The load balancer itself is packaged as an ns-3 application so I can
// schedule it like any other app on the simulated node.

class LoadBalancerApp : public Application
{
public:
  // I keep the list of algorithms in one place so command-line parsing stays tidy.
  enum Alg { RR=0, LC=1, RANDOM=2, LRT=3, WRR=4 };

  LoadBalancerApp();
  virtual ~LoadBalancerApp();
  void Setup(uint16_t listenPort, std::vector<Address> backends, uint16_t backendPort);
  void SetAlgorithm(Alg a);
  void SetWeights(const std::vector<uint32_t>& weights);
  void SetVerbose(bool verbose) { m_verbose = verbose; }
  
  // Statistics methods for verification
  std::vector<uint32_t> GetRequestCounts() const { return m_requestCounts; }
  std::vector<Time> GetAvgResponseTimes() const { return m_avgResponseTime; }
  std::vector<uint32_t> GetResponseCounts() const { return m_responseCount; }
  std::vector<uint32_t> GetWeights() const { return m_weights; }
  void PrintStatistics() const;

private:
  virtual void StartApplication(void);
  virtual void StopApplication(void);
  void HandleRead(Ptr<Socket> socket);            // Main RX loop from clients
  uint32_t SelectServerIndex(const Address &client); // Dispatch decision
  void UpdateResponseTime(uint32_t serverIdx, Time responseTime);
  void PrintGeneralMetrics(const DistributionMetrics &metrics) const;
  void PrintAlgorithmVerification(const DistributionMetrics &metrics) const;

  Ptr<Socket> m_socket;
  uint16_t m_listenPort;
  std::vector<Address> m_backends;
  uint16_t m_backendPort;
  Alg m_algo;
  uint32_t m_rrIndex;
  std::vector<uint32_t> m_activeConns;
  std::vector<uint32_t> m_requestCounts;  // Track requests per server for statistics
  
  // For Least Response Time (LRT)
  std::vector<Time> m_avgResponseTime;  // Average response time per server
  std::vector<uint32_t> m_responseCount;  // Number of responses per server
  std::map<uint32_t, Time> m_requestTimes;  // Track request send times by packet ID
  
  // For Weighted Round Robin (WRR)
  std::vector<uint32_t> m_weights;  // Weights for each server
  std::vector<uint32_t> m_currentWeights;  // Current weight counters
  uint32_t m_wrrIndex;  // Current WRR index
  
  bool m_verbose;  // Enable verbose logging for debugging
};

} // namespace ns3

#endif // LOAD_BALANCER_H
