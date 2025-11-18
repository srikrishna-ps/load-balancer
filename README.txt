This is the load-balancer sample project prepared for NS-3.
Place the "load-balancer" folder under scratch/ in your ns-3 root and run:
  ./ns3 build
  ./ns3 run "scratch/load-balancer/load-balancer-sim.cc --algo=RR"

The project auto-generates throughput.dat and will attempt to call gnuplot (if installed)
to create throughput.png.
