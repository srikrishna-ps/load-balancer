## Performance Evaluation of Static and Dynamic Load Balancing algorithms over a wired backhaul network

We built this project to compare different load-balancing strategies inside ns-3. The
setup is intentionally straightforward: a bunch of UDP clients talk to a single load balancer,
which forwards the traffic to a pool of backend servers. Each algorithm exposes its behavior
both through the simulation traces (per-server throughput, NetAnim, etc.) and through the
console-friendly statistics printed at the end of each run.

### Folder Map

* `client-app.*` – tiny UDP generator. Each client sends a known number of packets at a random
  interval so the balancer has a steady stream of work.
* `server-app.*` – backend echo server. I can assign different processing delays to make the
  Least Response Time (LRT) algo pick favorites.
* `load-balancer.*` – the heart of the experiment. Includes Round Robin (RR), Least Connection
  (LC), Random, Weighted Round Robin (WRR), and Least Response Time (LRT) along with the metrics
  that show up in the report.
* `stats-utils.*` – helper math for fairness, variance, and latency summaries.
* `throughput-helper.*` + `throughput*.dat` – lightweight counters plus the data files that feed
  gnuplot.
* `load-balancer-sim.cc` – scenario wiring (topology, command-line options, NetAnim layout).

### Setup Guide

1. Clone or extract ns-3 (I used 3.45).
2. Drop this `load-balancer` folder under `<ns3-root>/scratch/`.
3. From the ns-3 root, build everything once:

   ```
   ./ns3 build        # on Linux/macOS
   .\ns3 build        # on Windows PowerShell
   ```

4. Optional but recommended: make sure `gnuplot` is on your PATH if you want the PNG throughput
   plot to appear automatically.

### How it is usually Run

Here are the exact commands we ran while preparing the report (feel free to mix and match):

```
./ns3 run "load-balancer/load-balancer-sim --nClients=25 --nServers=5 --algo=RR --simTime=30"
./ns3 run "load-balancer/load-balancer-sim --nClients=25 --nServers=5 --algo=LC --simTime=30"
./ns3 run "load-balancer/load-balancer-sim --nClients=25 --nServers=5 --algo=RANDOM --simTime=30"
./ns3 run "load-balancer/load-balancer-sim --nClients=25 --nServers=5 --algo=LRT --simTime=30"
./ns3 run "load-balancer/load-balancer-sim --nClients=25 --nServers=5 --algo=WRR --simTime=30"
```

Every run writes:

* Per-server throughput logs (`throughput_srv*.dat`) plus `throughput.dat`.
* A ready-to-plot gnuplot script (`throughput.plt`) and, if gnuplot exists, `throughput.png`.
* NetAnim trace (`load-balancer-animation.xml`) for visualizing flow animations.
* A friendly stats table in the console summarizing fairness, CV, response times, etc.

### Tweaking Parameters

* `--nClients` / `--nServers` – scale the test.
* `--algo` – one of `RR`, `LC`, `RANDOM`, `WRR`, `LRT`.
* `--simTime` – seconds to run. I stick to 30s for consistent comparisons.
* Inside `load-balancer-sim.cc` you can adjust server weights (WRR) or processing delays to
  craft new experiments.

### Reading the Output

* RR and Random should hover near perfect fairness (Jain’s Index ≈ 1, CV ≈ 0).
* LC reacts to active connection counts; expect some imbalance if workloads vary.
* WRR should match the configured weights exactly (make sure the weights array aligns with the
  number of servers).
* LRT intentionally shifts most traffic to the fastest server. Look at the “System Avg Response
  Time” line to see the payoff.