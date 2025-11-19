#include "common-headers.h"
#include "ns3/simulator.h"
#include "ns3/log.h"
// Straightforward serialization routines—kept verbose for transparency.

namespace ns3 {

TypeId CommonHeader::GetTypeId(void)
{
  static TypeId tid = TypeId("ns3::CommonHeader").SetParent<Header>().AddConstructor<CommonHeader>();
  return tid;
}
TypeId CommonHeader::GetInstanceTypeId(void) const { return GetTypeId(); }
uint32_t CommonHeader::GetSerializedSize(void) const { return sizeof(uint32_t) + sizeof(double); }
void CommonHeader::Serialize(Buffer::Iterator i) const {
  i.WriteHtonU32(m_id);
  uint64_t ns = (uint64_t)(m_time * 1e9);
  i.WriteHtolsbU64(ns);
}
uint32_t CommonHeader::Deserialize(Buffer::Iterator i) {
  m_id = i.ReadNtohU32();
  uint64_t ns = i.ReadLsbtohU64();
  m_time = double(ns) / 1e9;
  return GetSerializedSize();
}
void CommonHeader::Print(std::ostream &os) const {
  os << "id=" << m_id << " time=" << m_time;
}

} // namespace ns3
