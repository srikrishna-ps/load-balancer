#ifndef STATS_UTILS_H
#define STATS_UTILS_H

/**
 * These helpers keep my math in one tidy corner. Instead of cluttering the
 * load-balancer source with formulas, I calculate fairness, variance, and
 * response-time summaries here.
 */
#include <vector>
#include "ns3/nstime.h"

namespace ns3 {

struct DistributionMetrics
{
  uint32_t totalRequests;          // handy for percentage math
  double meanRequests;             // average requests per server
  double standardDeviation;        // how far each server strays from the mean
  double coefficientOfVariation;   // normalized std dev (std/mean)
  double fairnessIndex;            // Jain's fairness index
  double minPercentage;            // minimum share across servers
  double maxPercentage;            // maximum share across servers
};

// Crunches high-level distribution summaries (mean, fairness, etc.)
DistributionMetrics ComputeDistributionMetrics(const std::vector<uint32_t> &counts);
// Weighted average using per-server response estimates
Time ComputeSystemAverageResponse(const std::vector<Time> &avgResponse,
                                  const std::vector<uint32_t> &counts);
Time ComputeMinResponseTime(const std::vector<Time> &avgResponse,
                            const std::vector<uint32_t> &counts);
Time ComputeMaxResponseTime(const std::vector<Time> &avgResponse,
                            const std::vector<uint32_t> &counts);

} // namespace ns3

#endif // STATS_UTILS_H

