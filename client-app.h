#ifndef CLIENT_APP_H
#define CLIENT_APP_H

/**
 * Lightweight UDP client that keeps the load balancer busy. I use it to
 * generate repeatable (but slightly randomized) traffic from each simulated node.
 */
#include "ns3/application.h"
#include "ns3/address.h"
#include "ns3/ptr.h"
#include "ns3/socket.h"
#include "ns3/nstime.h"

namespace ns3 {

// Simple application: send UDP packets at a fixed rate to the load balancer.

class ClientApp : public Application
{
public:
  ClientApp();
  virtual ~ClientApp();
  void Setup(Address serverAddress, uint32_t clientId, uint32_t nPackets, Time interval);

private:
  virtual void StartApplication(void);
  virtual void StopApplication(void);
  void SendPacket(void);
  void HandleRead(Ptr<Socket> socket);

  Ptr<Socket> m_socket;
  Address m_serverAddress;
  uint32_t m_clientId;
  uint32_t m_nPackets;
  Time m_interval;
  EventId m_sendEvent;
  uint32_t m_packetsSent;
};

} // namespace ns3

#endif // CLIENT_APP_H
