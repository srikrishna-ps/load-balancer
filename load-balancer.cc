/**
 * This translation unit is where the balancing logic actually lives.
 * I treat it as the brain of the project: select a backend, forward packets,
 * and keep track of the storytelling metrics I want to discuss in my report.
 */
#include "load-balancer.h"
#include "ns3/log.h"
#include "ns3/inet-socket-address.h"
#include "ns3/udp-socket-factory.h"
#include "common-headers.h"
#include <cstdlib>
#include <iostream>
#include <iomanip>
#include <algorithm>
#include "ns3/simulator.h"

namespace ns3 {

NS_LOG_COMPONENT_DEFINE ("LoadBalancerApp");

LoadBalancerApp::LoadBalancerApp() : m_socket(0), m_listenPort(9000), m_backendPort(9100),
  m_algo(RR), m_rrIndex(0), m_wrrIndex(0), m_verbose(false) {}

LoadBalancerApp::~LoadBalancerApp() { m_socket = 0; }

void LoadBalancerApp::Setup(uint16_t listenPort, std::vector<Address> backends, uint16_t backendPort)
{
  // I store the raw configuration so the app can re-use it while running.
  m_listenPort = listenPort;
  m_backends = backends;
  m_backendPort = backendPort;
  m_activeConns.assign(m_backends.size(), 0);
  m_requestCounts.assign(m_backends.size(), 0);  // Initialize request counters
  
  // Initialize LRT tracking
  m_avgResponseTime.assign(m_backends.size(), Seconds(0));
  m_responseCount.assign(m_backends.size(), 0);
  
  // Initialize WRR with equal weights (1 for each server)
  m_weights.assign(m_backends.size(), 1);
  m_currentWeights = m_weights;  // Initialize current weights to max weights
}

void LoadBalancerApp::SetAlgorithm(Alg a) { m_algo = a; }

void LoadBalancerApp::SetWeights(const std::vector<uint32_t>& weights)
{
  if (weights.size() == m_backends.size())
  {
    // WRR only makes sense when the weight vector matches the backend count.
    m_weights = weights;
    m_currentWeights = weights;  // Initialize current weights to max weights
  }
}

void LoadBalancerApp::StartApplication(void)
{
  if (!m_socket)
  {
    // One UDP socket listens to every client. Individual forwarding sockets are created ad-hoc.
    m_socket = Socket::CreateSocket(GetNode(), UdpSocketFactory::GetTypeId());
    InetSocketAddress local = InetSocketAddress(Ipv4Address::GetAny(), m_listenPort);
    m_socket->Bind(local);
    m_socket->SetRecvCallback(MakeCallback(&LoadBalancerApp::HandleRead, this));
    NS_LOG_INFO("LoadBalancer listening on port " << m_listenPort);
  }
}

void LoadBalancerApp::StopApplication(void)
{
  if (m_socket) m_socket->Close();
}

uint32_t LoadBalancerApp::SelectServerIndex(const Address &client)
{
  if (m_backends.empty()) return 0;
  switch(m_algo)
  {
    case RR:
      return (m_rrIndex++) % m_backends.size();
    case RANDOM:
      return rand() % m_backends.size();
    case LC:
    {
      // Classic least-connection scan: find the server that is currently least busy.
      uint32_t idx = 0;
      uint32_t min = m_activeConns[0];
      for (size_t i=1;i<m_activeConns.size();++i) {
        if (m_activeConns[i] < min) { min = m_activeConns[i]; idx = i; }
      }
      return idx;
    }
    case LRT:
    {
      // Select server with least average response time
      // Strategy: Prefer servers with no response data (untested, might be fast)
      // If all have data, pick the one with lowest response time
      uint32_t idx = 0;
      bool foundUntested = (m_responseCount[0] == 0);
      
      // First pass: Find untested servers (no response data yet)
      if (!foundUntested) {
        for (size_t i=1; i<m_backends.size(); ++i) {
          if (m_responseCount[i] == 0) {
            foundUntested = true;
            idx = i;
            break;
          }
        }
      }
      
      // If we found an untested server, use least connections among untested
      if (foundUntested) {
        uint32_t minConns = m_activeConns[idx];
        for (size_t i=0; i<m_backends.size(); ++i) {
          if (m_responseCount[i] == 0 && m_activeConns[i] < minConns) {
            minConns = m_activeConns[i];
            idx = i;
          }
        }
        if (m_verbose) {
          NS_LOG_INFO("LRT: Selected untested server " << idx << " (least connections=" 
                     << minConns << ")");
        }
        return idx;
      }
      
      // All servers have response data - pick the one with lowest response time
      Time minTime = m_avgResponseTime[0];
      for (size_t i=1; i<m_backends.size(); ++i) {
        if (m_avgResponseTime[i] < minTime) {
          minTime = m_avgResponseTime[i];
          idx = i;
        }
      }
      if (m_verbose) {
        double avgMs = m_avgResponseTime[idx].GetSeconds() * 1000.0;
        NS_LOG_INFO("LRT: Selected server " << idx << " (avg response time=" 
                   << std::fixed << std::setprecision(3) << avgMs << " ms)");
      }
      return idx;
    }
    case WRR:
    {
      // Weighted Round Robin implementation
      while (true) {
        m_wrrIndex = (m_wrrIndex + 1) % m_backends.size();
        if (m_currentWeights[m_wrrIndex] > 0) {
          m_currentWeights[m_wrrIndex]--;
          uint32_t selected = m_wrrIndex;
          // Reset weights when all are zero
          bool allZero = true;
          for (size_t i=0; i<m_currentWeights.size(); ++i) {
            if (m_currentWeights[i] > 0) {
              allZero = false;
              break;
            }
          }
          if (allZero) {
            m_currentWeights = m_weights;
            if (m_verbose) {
              NS_LOG_INFO("WRR: Reset weights, starting new round");
            }
          }
          if (m_verbose) {
            NS_LOG_INFO("WRR: Selected server " << selected << " (weight=" 
                       << m_weights[selected] << ", remaining=" 
                       << m_currentWeights[selected] << ")");
          }
          return selected;
        }
      }
    }
    default: return 0;
  }
}

void LoadBalancerApp::UpdateResponseTime(uint32_t serverIdx, Time responseTime)
{
  if (serverIdx >= m_avgResponseTime.size()) return;
  
  // Update running average response time
  uint32_t count = m_responseCount[serverIdx];
  if (count == 0) {
    m_avgResponseTime[serverIdx] = responseTime;
  } else {
    // Exponential moving average: new_avg = (old_avg * 0.7) + (new_time * 0.3)
    m_avgResponseTime[serverIdx] = Seconds(
      m_avgResponseTime[serverIdx].GetSeconds() * 0.7 + responseTime.GetSeconds() * 0.3
    );
  }
  m_responseCount[serverIdx]++;
}

void LoadBalancerApp::PrintStatistics() const
{
  std::cout << "\n========== Load Balancer Statistics ==========\n";
  std::cout << "Algorithm: ";
  switch(m_algo) {
    case RR: std::cout << "Round Robin"; break;
    case LC: std::cout << "Least Connection"; break;
    case RANDOM: std::cout << "Random"; break;
    case LRT: std::cout << "Least Response Time"; break;
    case WRR: std::cout << "Weighted Round Robin"; break;
    default: std::cout << "Unknown"; break;
  }
  std::cout << "\n";
  std::cout << "Total Requests: ";
  uint32_t totalRequests = 0;
  for (size_t i = 0; i < m_requestCounts.size(); ++i) {
    totalRequests += m_requestCounts[i];
  }
  std::cout << totalRequests << "\n\n";
  
  std::cout << "Server Distribution:\n";
  std::cout << "Server | Requests | Percentage |";
  if (m_algo == WRR) {
    std::cout << " Weight |";
  }
  if (m_algo == LRT) {
    std::cout << " Avg Response Time (ms) | Response Count |";
  }
  std::cout << "\n";
  std::cout << "-------|----------|------------|";
  if (m_algo == WRR) {
    std::cout << "-------|";
  }
  if (m_algo == LRT) {
    std::cout << "------------------------|----------------|";
  }
  std::cout << "\n";
  
  for (size_t i = 0; i < m_backends.size(); ++i) {
    double percentage = totalRequests > 0 ? (100.0 * m_requestCounts[i] / totalRequests) : 0.0;
    std::cout << "  " << i << "    |  " << std::setw(6) << m_requestCounts[i] 
              << " |  " << std::fixed << std::setprecision(2) << std::setw(6) << percentage << "%  |";
    
    if (m_algo == WRR) {
      std::cout << "  " << std::setw(3) << m_weights[i] << "  |";
    }
    if (m_algo == LRT) {
      double avgMs = m_avgResponseTime[i].GetSeconds() * 1000.0;
      std::cout << "  " << std::setw(20) << std::fixed << std::setprecision(3) << avgMs 
                << "  |  " << std::setw(12) << m_responseCount[i] << "  |";
    }
    std::cout << "\n";
  }
  std::cout << "===============================================\n\n";

  DistributionMetrics metrics = ComputeDistributionMetrics(m_requestCounts);
  PrintGeneralMetrics(metrics);
  PrintAlgorithmVerification(metrics);
}

void LoadBalancerApp::PrintGeneralMetrics(const DistributionMetrics &metrics) const
{
  std::cout << "========== General Metrics ==========\n";
  std::cout << "Total Requests: " << metrics.totalRequests << "\n";
  if (!m_requestCounts.empty())
  {
    std::cout << "Mean Requests/Server: " << std::fixed << std::setprecision(2)
              << metrics.meanRequests << "\n";
    std::cout << "Std Dev Requests: " << metrics.standardDeviation << "\n";
    std::cout << "Coefficient of Variation: " << std::setprecision(4)
              << metrics.coefficientOfVariation << "\n";
    std::cout << "Jain's Fairness Index: " << std::setprecision(4)
              << metrics.fairnessIndex << " (1.0 = perfectly fair)\n";
    if (metrics.totalRequests > 0)
    {
      std::cout << "Min Percentage: " << std::setprecision(2)
                << metrics.minPercentage << "%, Max Percentage: "
                << metrics.maxPercentage << "%\n";
    }
  }

  if (m_algo == LRT)
  {
    Time avg = ComputeSystemAverageResponse(m_avgResponseTime, m_responseCount);
    Time min = ComputeMinResponseTime(m_avgResponseTime, m_responseCount);
    Time max = ComputeMaxResponseTime(m_avgResponseTime, m_responseCount);
    std::cout << "System Avg Response Time: " << std::setprecision(3)
              << avg.GetSeconds() * 1000.0 << " ms\n";
    std::cout << "Min Response Time: " << min.GetSeconds() * 1000.0
              << " ms, Max Response Time: " << max.GetSeconds() * 1000.0 << " ms\n";
    if (max.GetSeconds() > 0)
    {
      std::cout << "Response Time Spread: "
                << (max.GetSeconds() - min.GetSeconds()) * 1000.0 << " ms\n";
    }
  }

  std::cout << "=====================================\n\n";
}

void LoadBalancerApp::PrintAlgorithmVerification(const DistributionMetrics &metrics) const
{
  if (m_backends.empty()) return;

  switch (m_algo)
  {
    case RR:
    {
      std::cout << "RR Verification:\n";
      double ideal = 100.0 / m_backends.size();
      for (size_t i = 0; i < m_backends.size(); ++i)
      {
        double actual = (metrics.totalRequests > 0)
                            ? (100.0 * m_requestCounts[i] / metrics.totalRequests)
                            : 0.0;
        std::cout << "  Server " << i << ": Actual " << std::fixed << std::setprecision(2)
                  << actual << "% vs Ideal " << ideal << "%\n";
      }
      std::cout << "  Fairness Index: " << std::setprecision(4) << metrics.fairnessIndex
                << ", CV: " << metrics.coefficientOfVariation << "\n\n";
      break;
    }
    case LC:
    {
      std::cout << "Least Connection Verification:\n";
      std::cout << "  Request Std Dev: " << std::fixed << std::setprecision(3)
                << metrics.standardDeviation << "\n";
      std::cout << "  Fairness Index: " << std::setprecision(4)
                << metrics.fairnessIndex << "\n\n";
      break;
    }
    case RANDOM:
    {
      std::cout << "Random Verification:\n";
      double ideal = 100.0 / m_backends.size();
      for (size_t i = 0; i < m_backends.size(); ++i)
      {
        double actual = (metrics.totalRequests > 0)
                            ? (100.0 * m_requestCounts[i] / metrics.totalRequests)
                            : 0.0;
        std::cout << "  Server " << i << ": Actual " << std::fixed << std::setprecision(2)
                  << actual << "% (ideal " << ideal << "%, random variance expected)\n";
      }
      std::cout << "  Fairness Index: " << std::setprecision(4) << metrics.fairnessIndex
                << ", CV: " << metrics.coefficientOfVariation << "\n\n";
      break;
    }
    case LRT:
    {
      std::cout << "LRT Verification:\n";
      std::cout << "Servers ranked by average response time (lower is better):\n";
      std::vector<std::pair<uint32_t, double>> rankings;
      for (size_t i = 0; i < m_backends.size(); ++i)
      {
        double avgMs = m_avgResponseTime[i].GetSeconds() * 1000.0;
        rankings.push_back(std::make_pair(i, avgMs));
      }
      std::sort(rankings.begin(), rankings.end(),
                [](const std::pair<uint32_t, double> &a,
                   const std::pair<uint32_t, double> &b) {
                  return a.second < b.second;
                });
      for (size_t i = 0; i < rankings.size(); ++i)
      {
        std::cout << "  " << (i + 1) << ". Server " << rankings[i].first << " - "
                  << std::fixed << std::setprecision(3) << rankings[i].second << " ms\n";
      }
      std::cout << "\n";
      break;
    }
    case WRR:
    {
      std::cout << "WRR Verification:\n";
      uint32_t totalWeight = 0;
      for (auto w : m_weights) totalWeight += w;
      std::cout << "Total Weight: " << totalWeight << "\n";
      for (size_t i = 0; i < m_backends.size(); ++i)
      {
        double expectedPct =
            totalWeight > 0 ? (100.0 * static_cast<double>(m_weights[i]) / totalWeight) : 0.0;
        double actualPct = (metrics.totalRequests > 0)
                               ? (100.0 * static_cast<double>(m_requestCounts[i]) /
                                  metrics.totalRequests)
                               : 0.0;
        std::cout << "  Server " << i << ": Expected " << std::fixed << std::setprecision(2)
                  << expectedPct << "%, Actual " << actualPct << "%\n";
      }
      std::cout << "\n";
      break;
    }
    default:
      break;
  }
}

void LoadBalancerApp::HandleRead(Ptr<Socket> socket)
{
  Ptr<Packet> packet;
  Address from;
  while ((packet = socket->RecvFrom(from)))
  {
    // Extract packet ID for tracking (if using CommonHeader)
    CommonHeader header;
    Time requestTime = Simulator::Now();
    uint32_t packetId = 0;
    if (packet->PeekHeader(header) == header.GetSerializedSize()) {
      packet->RemoveHeader(header);
      packetId = header.GetId();
      packet->AddHeader(header);  // Put it back
    }
    
    // Pick whichever server best fits the currently selected algorithm.
    uint32_t idx = SelectServerIndex(from);
    Address srv = m_backends[idx];
    
    // Track request for statistics
    m_requestCounts[idx]++;

    // Send the packet toward the backend over a brand new UDP socket for simplicity.
    Ptr<Socket> f = Socket::CreateSocket(GetNode(), UdpSocketFactory::GetTypeId());
    f->Connect(InetSocketAddress(InetSocketAddress::ConvertFrom(srv).GetIpv4(), m_backendPort));
    f->Send(packet);
    f->Close();

    // increment active conns temporarily (best-effort)
    m_activeConns[idx]++;

    // For LRT: Track request time and estimate response time
    // Server processing delay is 1ms, plus network delay (estimated 2ms each way)
    // Total estimated response time: 1ms processing + 4ms network = ~5ms
    // We'll use a more dynamic estimate based on active connections
    if (m_algo == LRT) {
      Time estimatedResponseTime = MilliSeconds(5 + m_activeConns[idx] * 2);
      m_requestTimes[packetId] = requestTime;
      
      // Schedule response time update after estimated completion
      Simulator::Schedule(estimatedResponseTime, [this, idx, estimatedResponseTime]() {
        UpdateResponseTime(idx, estimatedResponseTime);
      });
    }

    // After a small delay we assume the simulated work finished and undo the LC counter.
    Simulator::Schedule(MilliSeconds(10), [this, idx]() {
      if (m_activeConns[idx] > 0) m_activeConns[idx]--;
    });
  }
}

} // namespace ns3
