#ifndef SERVER_APP_H
#define SERVER_APP_H

/**
 * The server application emulates a backend worker: it receives a UDP packet,
 * simulates a bit of processing delay, and echoes the data back to the client.
 */
#include "ns3/application.h"
#include "ns3/address.h"
#include "ns3/ptr.h"
#include "ns3/socket.h"
#include "ns3/nstime.h"

namespace ns3 {

// Acts as the backend worker in the simulation.

class ServerApp : public Application
{
public:
  ServerApp();
  virtual ~ServerApp();
  void Setup(uint16_t port, Time processingDelay);
  void SetServerId (uint32_t id);

private:
  virtual void StartApplication(void);
  virtual void StopApplication(void);
  void HandleRead(Ptr<Socket> socket);

  Ptr<Socket> m_socket;
  uint16_t m_port;
  Time m_processingDelay;
  uint32_t m_serverId;
  static uint64_t s_totalBytes; // tracked for throughput
};

} // namespace ns3

#endif // SERVER_APP_H
