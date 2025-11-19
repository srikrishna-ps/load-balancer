/**
 * Backend logic: keep track of bytes processed, simulate a processing delay,
 * and echo responses. The load balancer watches these stats to judge fairness.
 */
#include "server-app.h"
#include "ns3/log.h"
#include "ns3/inet-socket-address.h"
#include "common-headers.h"
#include "throughput-helper.h"
#include <atomic>
#include <fstream>
#include "ns3/udp-socket-factory.h"
#include "ns3/simulator.h"

namespace ns3 {

NS_LOG_COMPONENT_DEFINE ("ServerApp");

uint64_t ServerApp::s_totalBytes = 0;

ServerApp::ServerApp() : m_socket(0), m_port(9100), m_processingDelay(MilliSeconds(1)), m_serverId(0) {}
ServerApp::~ServerApp() { m_socket = 0; }

void ServerApp::Setup(uint16_t port, Time processingDelay)
{
  // Each server can have a unique processing time so LRT can notice differences.
  m_port = port;
  m_processingDelay = processingDelay;
}

void ServerApp::SetServerId (uint32_t id)
{
  m_serverId = id;
}

void ServerApp::StartApplication(void)
{
  if (!m_socket)
  {
    m_socket = Socket::CreateSocket(GetNode(), UdpSocketFactory::GetTypeId());
    InetSocketAddress local = InetSocketAddress(Ipv4Address::GetAny(), m_port);
    m_socket->Bind(local);
    m_socket->SetRecvCallback(MakeCallback(&ServerApp::HandleRead, this));
  }
}

void ServerApp::StopApplication(void)
{
  if (m_socket) m_socket->Close();
}

void ServerApp::HandleRead(Ptr<Socket> socket)
{
  Ptr<Packet> packet;
  Address from;
  while ((packet = socket->RecvFrom(from)))
  {
    // simulate processing delay and echo
    uint32_t sz = packet->GetSize();
    s_totalBytes += sz;
    AddServerBytes(m_serverId, sz); // used for external throughput logging
    Ptr<Packet> pcopy = packet->Copy();
    Simulator::Schedule(m_processingDelay, [socket, pcopy, from](){
      socket->SendTo(pcopy, 0, from);
    });
  }
}

} // namespace ns3
