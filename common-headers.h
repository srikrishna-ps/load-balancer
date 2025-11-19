#ifndef COMMON_HEADERS_H
#define COMMON_HEADERS_H

/**
 * Shared packet header that carries a packet id and timestamp.
 * Keeping it tiny makes it easy to reason about latency in the analysis.
 */
#include "ns3/header.h"
#include "ns3/nstime.h"

namespace ns3 {

class CommonHeader : public Header
{
public:
  CommonHeader() : m_id(0), m_time(0.0) {}
  CommonHeader(uint32_t id, double t) : m_id(id), m_time(t) {}
  void SetId(uint32_t id) { m_id = id; }
  void SetTime(double t) { m_time = t; }
  uint32_t GetId() const { return m_id; }
  double GetTime() const { return m_time; }

  static TypeId GetTypeId(void);
  virtual TypeId GetInstanceTypeId(void) const;
  virtual void Serialize(Buffer::Iterator start) const;
  virtual uint32_t Deserialize(Buffer::Iterator start);
  virtual uint32_t GetSerializedSize(void) const;
  virtual void Print(std::ostream &os) const;

private:
  uint32_t m_id;
  double m_time;
};

} // namespace ns3

#endif // COMMON_HEADERS_H
