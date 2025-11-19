/**
 * Implementation for the traffic generator. Nothing fancy: open a UDP socket,
 * send fixed-size packets, and wait for the echo from the servers.
 */
#include "client-app.h"
#include "ns3/log.h"
#include "ns3/inet-socket-address.h"
#include "common-headers.h"
#include "ns3/udp-socket-factory.h"
#include "ns3/simulator.h"

namespace ns3 {

NS_LOG_COMPONENT_DEFINE ("ClientApp");

ClientApp::ClientApp()
  : m_socket(0), m_clientId(0), m_nPackets(0), m_interval(Seconds(1.0)), m_packetsSent(0)
{
}

ClientApp::~ClientApp()
{
  m_socket = 0;
}

void ClientApp::Setup(Address serverAddress, uint32_t clientId, uint32_t nPackets, Time interval)
{
  // Each instance remembers who it is, where to send data, and how chatty to be.
  m_serverAddress = serverAddress;
  m_clientId = clientId;
  m_nPackets = nPackets;
  m_interval = interval;
}

void ClientApp::StartApplication(void)
{
  if (!m_socket)
  {
    // One socket per client: connect once and reuse for all packets.
    m_socket = Socket::CreateSocket(GetNode(), UdpSocketFactory::GetTypeId());
    m_socket->Connect(m_serverAddress);
    m_socket->SetRecvCallback(MakeCallback(&ClientApp::HandleRead, this));
  }
  m_packetsSent = 0;
  SendPacket();
}

void ClientApp::StopApplication(void)
{
  if (m_sendEvent.IsRunning()) // deprecated but safe; NS-3 warns but ok
    Simulator::Cancel(m_sendEvent);
  if (m_socket)
    m_socket->Close();
}

void ClientApp::SendPacket(void)
{
  if (m_packetsSent >= m_nPackets) return;
  Ptr<Packet> p = Create<Packet>(512);
  CommonHeader h;
  // Embedding the packet id/time helps the balancer gather latency stats later.
  h.SetId(m_packetsSent);
  h.SetTime(Simulator::Now().GetSeconds());
  p->AddHeader(h);
  m_socket->Send(p);
  m_packetsSent++;
  m_sendEvent = Simulator::Schedule(m_interval, &ClientApp::SendPacket, this);
}

void ClientApp::HandleRead(Ptr<Socket> socket)
{
  Ptr<Packet> packet;
  while ((packet = socket->Recv()))
  {
    // the client simply consumes the response; actual latency accounted elsewhere
  }
}

} // namespace ns3
