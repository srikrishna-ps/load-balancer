/**
 * This file is my sandbox: it wires up clients, the load balancer, and servers
 * into a tiny topology so I can experiment with different strategies and gather
 * the statistics shown in the report.
 */
#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/gnuplot.h"
#include <fstream>

#include "ns3/netanim-module.h"
#include "ns3/mobility-module.h"
#include <vector>
#include <cstdlib>
#include <functional>
#include "client-app.h"
#include "throughput-helper.h"
#include "server-app.h"
#include "load-balancer.h"

using namespace ns3;
NS_LOG_COMPONENT_DEFINE("LoadBalancerSim");

int main(int argc, char *argv[])
{
  // Default values that I usually tweak from the command line.
  uint32_t nClients = 25;
  uint32_t nServers = 5;
  double simTime = 30.0;
  uint16_t lbListenPort = 9000;
  uint16_t serverPort = 9100;
  std::string algoStr = "RR";

  CommandLine cmd;
  // Giving myself runtime knobs keeps the scenario flexible during analysis.
  cmd.AddValue("nClients", "Number of clients", nClients);
  cmd.AddValue("nServers", "Number of servers", nServers);
  cmd.AddValue("simTime", "Simulation time (s)", simTime);
  cmd.AddValue("algo", "Load balancing algorithm: RR|LC|RANDOM|LRT|WRR", algoStr);
  cmd.Parse(argc, argv);

  LoadBalancerApp::Alg algo = LoadBalancerApp::RR;
  if (algoStr == "LC") algo = LoadBalancerApp::LC;
  else if (algoStr == "RANDOM") algo = LoadBalancerApp::RANDOM;
  else if (algoStr == "LRT") algo = LoadBalancerApp::LRT;
  else if (algoStr == "WRR") algo = LoadBalancerApp::WRR;

  NodeContainer clients;
  clients.Create(nClients);
  NodeContainer lbNode;
  lbNode.Create(1);
  NodeContainer servers;
  servers.Create(nServers);

  // A simple star topology: every client ↔ LB ↔ server runs over identical links.
  PointToPointHelper p2p;
  p2p.SetDeviceAttribute("DataRate", StringValue("10Mbps"));
  p2p.SetChannelAttribute("Delay", StringValue("2ms"));

  InternetStackHelper stack;
  stack.Install(clients);
  stack.Install(lbNode);
  stack.Install(servers);

  std::vector<Ipv4InterfaceContainer> clientIfs;
  Ipv4AddressHelper address;
  for (uint32_t i = 0; i < nClients; ++i) {
    NodeContainer p; p.Add(clients.Get(i)); p.Add(lbNode.Get(0));
    NetDeviceContainer nd = p2p.Install(p);
    std::ostringstream subnet; subnet << "10." << i+1 << ".1.0";
    address.SetBase(Ipv4Address(subnet.str().c_str()), "255.255.255.0");
    clientIfs.push_back(address.Assign(nd));
  }

  std::vector<Ipv4InterfaceContainer> serverIfs;
  for (uint32_t i = 0; i < nServers; ++i) {
    NodeContainer p; p.Add(lbNode.Get(0)); p.Add(servers.Get(i));
    NetDeviceContainer nd = p2p.Install(p);
    std::ostringstream subnet; subnet << "192.168." << i+1 << ".0";
    address.SetBase(Ipv4Address(subnet.str().c_str()), "255.255.255.0");
    serverIfs.push_back(address.Assign(nd));
  }

  std::vector<Address> backends;
  for (uint32_t i = 0; i < nServers; ++i) {
    Ipv4Address a = serverIfs[i].GetAddress(1);
    backends.push_back(InetSocketAddress(a, serverPort));
  }

  InitServerCounters(nServers); // Used later for throughput tracking

  for (uint32_t i = 0; i < nServers; ++i) {
    Ptr<ServerApp> s = CreateObject<ServerApp>();
    s->Setup(serverPort, MilliSeconds(1));
    s->SetServerId(i);
    servers.Get(i)->AddApplication(s);
    s->SetStartTime(Seconds(0.5));
    s->SetStopTime(Seconds(simTime));
  }

  Ptr<LoadBalancerApp> lb = CreateObject<LoadBalancerApp>();
  lb->Setup(lbListenPort, backends, serverPort);
  lb->SetAlgorithm(algo);
  
  // Set weights for Weighted Round Robin (example: server 0 gets weight 3, others get weight 1)
  if (algo == LoadBalancerApp::WRR) {
    std::vector<uint32_t> weights(nServers, 1);
    if (nServers > 0) weights[0] = 3;  // Give first server higher weight as example
    lb->SetWeights(weights);
  }
  
  lbNode.Get(0)->AddApplication(lb);
  lb->SetStartTime(Seconds(0.2));
  lb->SetStopTime(Seconds(simTime));

  // Randomized clients
  Ptr<UniformRandomVariable> rand = CreateObject<UniformRandomVariable>();
  for (uint32_t i = 0; i < nClients; ++i) {
    Ptr<ClientApp> c = CreateObject<ClientApp>();
    Address dest = InetSocketAddress(clientIfs[i].GetAddress(1), lbListenPort);

    uint32_t pktCount = 150 + rand->GetInteger(0, 100);
    Time interval = MilliSeconds(20 + rand->GetInteger(0, 80));
    c->Setup(dest, i, pktCount, interval);
    clients.Get(i)->AddApplication(c);

    double start = rand->GetValue(0.5, 3.0);
    c->SetStartTime(Seconds(start));
    c->SetStopTime(Seconds(simTime));
  }

  // Data files
  for (uint32_t i = 0; i < nServers; ++i) {
    std::ostringstream fn; fn << "throughput_srv" << i << ".dat";
    std::ofstream f(fn.str().c_str());
    f << "#time_ms throughput_Mbps\n";
    f.close();
  }
  {
    std::ofstream comb("throughput.dat");
    comb << "#time_ms";
    for (uint32_t i = 0; i < nServers; ++i) comb << " srv" << i;
    comb << std::endl;
    comb.close();
  }

  std::vector<uint64_t> lastServerBytes(nServers, 0);
  // Every second I log per-server throughput to disk; handy for graphs later.
  std::function<void()> record = [&]() {
    double t_s = Simulator::Now().GetSeconds();
    double t_ms = t_s * 1000.0;
    std::vector<double> curThr(nServers, 0.0);

    for (uint32_t i = 0; i < nServers; ++i) {
      uint64_t cur = GetServerBytes(i);
      uint64_t delta = (cur >= lastServerBytes[i]) ? (cur - lastServerBytes[i]) : cur;
      double thrMbps = double(delta) * 8.0 / 1e6;
      std::ostringstream fn; fn << "throughput_srv" << i << ".dat";
      std::ofstream out(fn.str().c_str(), std::ios::app);
      out << (uint64_t)t_ms << " " << thrMbps << std::endl;
      out.close();
      curThr[i] = thrMbps;
      lastServerBytes[i] = cur;
    }

    std::ofstream comb("throughput.dat", std::ios::app);
    comb << (uint64_t)t_ms;
    for (uint32_t i = 0; i < nServers; ++i) comb << " " << curThr[i];
    comb << std::endl;
    comb.close();

    if (t_s < simTime - 0.001) Simulator::Schedule(Seconds(1.0), record);
  };
  Simulator::Schedule(Seconds(1.0), record);

  // Gnuplot
  {
    std::ofstream plt("throughput.plt");
    plt << "set terminal pngcairo size 900,600 enhanced font 'Verdana,10'\n";
    plt << "set output 'throughput.png'\n";
    plt << "set title 'Per-server Throughput (Mbps) over Time'\n";
    plt << "set xlabel 'Time (ms)'\n";
    plt << "set ylabel 'Throughput (Mbps)'\n";
    plt << "set grid\n";
    plt << "plot ";
    for (uint32_t i = 0; i < nServers; ++i) {
      std::ostringstream fn; fn << "'throughput_srv" << i << ".dat' using 1:2 with linespoints lw 2 title 'srv" << i << "'";
      plt << fn.str();
      if (i + 1 < nServers) plt << ", ";
    }
    plt.close();
  }

  //
  // -------------------------- FIXED NETANIM SECTION -------------------------
  //

  NodeContainer allNodes;
  allNodes.Add(clients);
  allNodes.Add(lbNode);
  allNodes.Add(servers);

  MobilityHelper mobility;
  mobility.SetMobilityModel("ns3::ConstantPositionMobilityModel");
  mobility.Install(allNodes);

  AnimationInterface anim("load-balancer-animation.xml");
  anim.EnablePacketMetadata(true);

  // Custom layout (clients left, LB center, servers right)
  for (uint32_t i = 0; i < clients.GetN(); ++i) {
      Ptr<ConstantPositionMobilityModel> m = clients.Get(i)->GetObject<ConstantPositionMobilityModel>();
      m->SetPosition(Vector(0.0, 30.0 * i, 0.0));
      anim.UpdateNodeDescription(clients.Get(i), "Client " + std::to_string(i));
      anim.UpdateNodeColor(clients.Get(i), 0, 0, 255);
  }

  Ptr<ConstantPositionMobilityModel> lbPos = lbNode.Get(0)->GetObject<ConstantPositionMobilityModel>();
  lbPos->SetPosition(Vector(100.0, 50.0, 0.0));
  anim.UpdateNodeDescription(lbNode.Get(0), "LoadBalancer");
  anim.UpdateNodeColor(lbNode.Get(0), 255,165,0);

  for (uint32_t i = 0; i < servers.GetN(); ++i) {
      Ptr<ConstantPositionMobilityModel> m = servers.Get(i)->GetObject<ConstantPositionMobilityModel>();
      m->SetPosition(Vector(200.0, 30.0 * i, 0.0));
      anim.UpdateNodeDescription(servers.Get(i), "Server " + std::to_string(i));
      anim.UpdateNodeColor(servers.Get(i), 0, 128, 0);
  }

  //
  // --------------------------------------------------------------------------
  //

  Simulator::Stop(Seconds(simTime + 0.1));
  Simulator::Run();
  
  // Print load balancer statistics for verification
  lb->PrintStatistics();
  
  Simulator::Destroy();

  std::system("gnuplot throughput.plt > /dev/null 2>&1 || true");
  return 0;
}
