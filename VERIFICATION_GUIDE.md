# Load Balancer Algorithm Verification Guide

This guide explains how to verify that the **Least Response Time (LRT)** and **Weighted Round Robin (WRR)** algorithms are working correctly.

## Quick Start - Simple Verification

The easiest way to verify the algorithms is to run the simulation and check the statistics printed at the end:

```bash
# Test WRR
./ns3 run "scratch/load-balancer/load-balancer-sim.cc --algo=WRR"

# Test LRT  
./ns3 run "scratch/load-balancer/load-balancer-sim.cc --algo=LRT"
```

At the end of the simulation, you'll see detailed statistics showing:
- Request distribution per server
- For WRR: Expected vs actual percentages based on weights
- For LRT: Server rankings by response time

## Quick Verification Steps

### 1. Build the Project
```bash
cd ns-3.45
./ns3 build
```

### 2. Test Weighted Round Robin (WRR)

Run the simulation with WRR algorithm:
```bash
./ns3 run "scratch/load-balancer/load-balancer-sim.cc --algo=WRR --nServers=5 --simTime=30"
```

**What to verify:**
- Check the statistics output at the end
- Server 0 should receive approximately **3x more requests** than other servers (weight 3 vs weight 1)
- Expected distribution: Server 0 should get ~37.5% (3/8), others ~12.5% each (1/8)
- The "WRR Verification" section shows expected vs actual percentages

**Expected Output Pattern:**
```
Server | Requests | Percentage | Weight |
-------|----------|------------|--------|
  0    |    XXXX  |    ~37.5%  |   3    |
  1    |    YYYY  |    ~12.5%  |   1    |
  2    |    YYYY  |    ~12.5%  |   1    |
  ...
```

### 3. Test Least Response Time (LRT)

Run the simulation with LRT algorithm:
```bash
./ns3 run "scratch/load-balancer/load-balancer-sim.cc --algo=LRT --nServers=5 --simTime=30"
```

**What to verify:**
- Check the statistics output at the end
- Servers with lower average response times should receive more requests
- The "LRT Verification" section shows servers ranked by response time
- Servers with faster response times should be selected more frequently
- The algorithm should adapt over time as response times change

**Expected Behavior:**
- Initially, requests may be distributed based on connection count (fallback)
- As response time data accumulates, servers with lower response times get more requests
- The distribution should favor faster servers

### 4. Compare with Other Algorithms

Compare WRR with Round Robin:
```bash
# Round Robin (equal distribution)
./ns3 run "scratch/load-balancer/load-balancer-sim.cc --algo=RR --nServers=5 --simTime=30"

# Weighted Round Robin (weighted distribution)
./ns3 run "scratch/load-balancer/load-balancer-sim.cc --algo=WRR --nServers=5 --simTime=30"
```

**Key Difference:**
- **RR**: All servers should get approximately equal requests (~20% each for 5 servers)
- **WRR**: Server 0 should get ~37.5%, others ~12.5% each (with default weights)

## Understanding the Statistics Output

### For WRR:
```
WRR Verification:
Total Weight: 7
Expected distribution (based on weights):
  Server 0: Expected 42.86%, Actual 42.50%
  Server 1: Expected 14.29%, Actual 14.20%
  ...
```
- Compare "Expected" vs "Actual" percentages
- They should be close (within a few percent due to randomness)
- If weights are [3,1,1,1,1], Server 0 should get ~3x more requests

### For LRT:
```
LRT Verification:
Servers ranked by average response time (lower is better):
  1. Server 2 - 5.234 ms
  2. Server 1 - 5.456 ms
  3. Server 0 - 5.678 ms
  ...
```
- Servers are ranked by response time
- The algorithm should prefer servers with lower response times
- Check that servers with faster response times receive more requests

## Advanced Testing

### Test with Custom Weights

Modify `load-balancer-sim.cc` to test different weight configurations:

```cpp
if (algo == LoadBalancerApp::WRR) {
  std::vector<uint32_t> weights(nServers, 1);
  weights[0] = 5;  // Server 0 gets 5x weight
  weights[1] = 3;  // Server 1 gets 3x weight
  // Others remain at 1
  lb->SetWeights(weights);
}
```

Then verify that the distribution matches: Server 0 should get 5/11 ≈ 45.5%, Server 1 gets 3/11 ≈ 27.3%, others get 1/11 ≈ 9.1% each.

### Test LRT with Different Server Loads

To better test LRT, you could modify server processing delays to create different response times:

```cpp
// In load-balancer-sim.cc, modify server setup:
for (uint32_t i = 0; i < nServers; ++i) {
  Ptr<ServerApp> s = CreateObject<ServerApp>();
  Time delay = MilliSeconds(1 + i * 2);  // Different delays per server
  s->Setup(serverPort, delay);
  // ...
}
```

This creates servers with different response times, and LRT should favor the faster ones.

## Visual Verification

1. **Throughput Graphs**: Check `throughput.png` to see the distribution visually
   - WRR: Server 0 should show higher throughput
   - LRT: Faster servers should show higher throughput

2. **Statistics Table**: The printed statistics show exact numbers for verification

## Common Issues

1. **WRR not showing weight distribution**: 
   - Make sure you're using `--algo=WRR`
   - Check that weights are set correctly in the code

2. **LRT showing equal distribution**:
   - LRT needs time to collect response time data
   - Try increasing `--simTime` to 60 or more seconds
   - Initially, it may use connection count as fallback

3. **Statistics not printing**:
   - Make sure the simulation completes successfully
   - Check that `PrintStatistics()` is called after `Simulator::Run()`

## Expected Results Summary

| Algorithm | Server 0 | Server 1-4 | Verification Method |
|-----------|----------|------------|---------------------|
| **RR** | ~20% | ~20% each | Equal distribution |
| **WRR** | ~37.5% | ~12.5% each | Weight ratio 3:1 |
| **LRT** | Variable | Variable | Faster servers get more |

