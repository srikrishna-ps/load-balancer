#include "stats-utils.h"
#include <numeric>
#include <cmath>
#include <limits>

// Nothing fancy here—just the raw math routines I reuse throughout the report.

namespace ns3 {

DistributionMetrics ComputeDistributionMetrics(const std::vector<uint32_t> &counts)
{
  DistributionMetrics metrics{};
  metrics.totalRequests = 0;

  if (counts.empty())
  {
    metrics.meanRequests = 0.0;
    metrics.standardDeviation = 0.0;
    metrics.coefficientOfVariation = 0.0;
    metrics.fairnessIndex = 0.0;
    metrics.minPercentage = 0.0;
    metrics.maxPercentage = 0.0;
    return metrics;
  }

  for (auto c : counts)
  {
    metrics.totalRequests += c;
  }

  // Average requests per server is the baseline for every other metric.
  metrics.meanRequests = static_cast<double>(metrics.totalRequests) / counts.size();

  double variance = 0.0;
  for (auto c : counts)
  {
    double diff = static_cast<double>(c) - metrics.meanRequests;
    variance += diff * diff;
  }
  variance /= counts.size();
  metrics.standardDeviation = std::sqrt(variance);
  metrics.coefficientOfVariation =
      (metrics.meanRequests > 0.0) ? (metrics.standardDeviation / metrics.meanRequests) : 0.0;

  // Jain's Fairness Index is my go-to number when presenting balance quality.
  double sum = 0.0;
  double sumSquared = 0.0;
  for (auto c : counts)
  {
    double x = static_cast<double>(c);
    sum += x;
    sumSquared += x * x;
  }
  metrics.fairnessIndex = (sum == 0.0) ? 0.0 : ((sum * sum) / (counts.size() * sumSquared));

  if (metrics.totalRequests > 0)
  {
    metrics.minPercentage = 100.0;
    metrics.maxPercentage = 0.0;
    for (auto c : counts)
    {
      double pct = 100.0 * static_cast<double>(c) / metrics.totalRequests;
      if (pct < metrics.minPercentage) metrics.minPercentage = pct;
      if (pct > metrics.maxPercentage) metrics.maxPercentage = pct;
    }
  }
  else
  {
    metrics.minPercentage = 0.0;
    metrics.maxPercentage = 0.0;
  }

  return metrics;
}

Time ComputeSystemAverageResponse(const std::vector<Time> &avgResponse,
                                  const std::vector<uint32_t> &counts)
{
  if (avgResponse.empty() || avgResponse.size() != counts.size())
  {
    return Seconds(0);
  }

  // Weighted average so busy servers influence the number proportionally.
  double numerator = 0.0;
  uint64_t total = 0;
  for (size_t i = 0; i < counts.size(); ++i)
  {
    numerator += avgResponse[i].GetSeconds() * static_cast<double>(counts[i]);
    total += counts[i];
  }
  if (total == 0) return Seconds(0);
  return Seconds(numerator / total);
}

Time ComputeMinResponseTime(const std::vector<Time> &avgResponse,
                            const std::vector<uint32_t> &counts)
{
  if (avgResponse.empty() || avgResponse.size() != counts.size())
  {
    return Seconds(0);
  }
  Time minTime = Seconds(std::numeric_limits<double>::infinity());
  bool found = false;
  for (size_t i = 0; i < counts.size(); ++i)
  {
    if (counts[i] == 0) continue;
    Time val = avgResponse[i];
    if (!found || val < minTime)
    {
      minTime = val;
      found = true;
    }
  }
  return found ? minTime : Seconds(0);
}

Time ComputeMaxResponseTime(const std::vector<Time> &avgResponse,
                            const std::vector<uint32_t> &counts)
{
  if (avgResponse.empty() || avgResponse.size() != counts.size())
  {
    return Seconds(0);
  }
  Time maxTime = Seconds(0);
  bool found = false;
  for (size_t i = 0; i < counts.size(); ++i)
  {
    if (counts[i] == 0) continue;
    Time val = avgResponse[i];
    if (!found || val > maxTime)
    {
      maxTime = val;
      found = true;
    }
  }
  return found ? maxTime : Seconds(0);
}

} // namespace ns3

