# How to Check Statistics Output on Windows

## Problem
If `output.txt` is empty, the simulation likely didn't run or there was a build error.

## Solution 1: Run Directly in Command Prompt (Recommended)

1. **Open Command Prompt (cmd.exe)** - NOT PowerShell
   - Press `Win + R`, type `cmd`, press Enter

2. **Navigate to ns-3 directory:**
   ```cmd
   cd C:\Users\sathw\BMSCE\Academia\Sem-7\NP\Tutorial\ns-allinone-3.45\ns-3.45
   ```

3. **Build first (if needed):**
   ```cmd
   ns3 build
   ```

4. **Run the simulation:**
   ```cmd
   ns3 run "scratch/load-balancer/load-balancer-sim.cc --algo=WRR --simTime=10"
   ```
   
   The statistics will appear **directly in the command prompt window** at the end.

5. **To save to file:**
   ```cmd
   ns3 run "scratch/load-balancer/load-balancer-sim.cc --algo=WRR --simTime=10" > output.txt 2>&1
   type output.txt
   ```

## Solution 2: Use the Batch File

1. Navigate to the load-balancer folder in File Explorer
2. Double-click `RUN_SIMULATION.bat`
3. It will build, run, and show the output

## Solution 3: Check for Build Errors

If output is still empty, check if the code compiles:

```cmd
cd C:\Users\sathw\BMSCE\Academia\Sem-7\NP\Tutorial\ns-allinone-3.45\ns-3.45
ns3 build 2>&1 | findstr /i "error"
```

If you see errors, the code needs to be fixed before running.

## Solution 4: Run Without Redirection First

To see what's happening:

```cmd
cd C:\Users\sathw\BMSCE\Academia\Sem-7\NP\Tutorial\ns-allinone-3.45\ns-3.45
ns3 run "scratch/load-balancer/load-balancer-sim.cc --algo=WRR --simTime=5"
```

Watch the output directly. You should see:
- Build messages (if rebuilding)
- Simulation progress
- **At the very end**: The statistics table starting with "========== Load Balancer Statistics =========="

## What the Statistics Look Like

You should see output like this at the end:

```
========== Load Balancer Statistics ==========
Algorithm: Weighted Round Robin
Total Requests: 5000

Server Distribution:
Server | Requests | Percentage | Weight |
-------|----------|------------|--------|
  0    |   1875   |   37.50%   |   3    |
  1    |    625   |   12.50%   |   1    |
  2    |    625   |   12.50%   |   1    |
  3    |    625   |   12.50%   |   1    |
  4    |    625   |   12.50%   |   1    |
===============================================

WRR Verification:
Total Weight: 7
Expected distribution (based on weights):
  Server 0: Expected 42.86%, Actual 37.50%
  Server 1: Expected 14.29%, Actual 12.50%
  ...
```

## Troubleshooting

### If output.txt is still empty:
1. **Check if ns3 is in your PATH:**
   ```cmd
   where ns3
   ```
   If not found, you need to use the full path or run from the ns-3 directory.

2. **Try running a simpler test:**
   ```cmd
   ns3 run "scratch/load-balancer/load-balancer-sim.cc --algo=RR --simTime=5"
   ```
   This should work if the basic setup is correct.

3. **Check for compilation errors:**
   Look for any error messages when running `ns3 build`

### If statistics don't appear:
- Make sure the simulation completes (wait for it to finish)
- Scroll up in the terminal - statistics appear at the END
- Try increasing `--simTime` to give more time for requests

## Quick Test Commands

**Test WRR (short simulation):**
```cmd
ns3 run "scratch/load-balancer/load-balancer-sim.cc --algo=WRR --simTime=10 --nClients=10 --nServers=3"
```

**Test LRT:**
```cmd
ns3 run "scratch/load-balancer/load-balancer-sim.cc --algo=LRT --simTime=10 --nClients=10 --nServers=3"
```

**View output file:**
```cmd
type output.txt
```
or
```cmd
notepad output.txt
```

