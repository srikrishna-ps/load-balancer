@echo off
REM Simple batch file to run the simulation and capture output
cd /d "%~dp0\..\..\.."
echo Building...
call ns3 build
if %ERRORLEVEL% NEQ 0 (
    echo Build failed!
    pause
    exit /b 1
)
echo.
echo Running simulation with WRR algorithm...
call ns3 run "scratch/load-balancer/load-balancer-sim.cc --algo=WRR --simTime=10" > output.txt 2>&1
echo.
echo Output saved to output.txt
echo Displaying last 100 lines:
echo ========================================
powershell -Command "Get-Content output.txt -Tail 100"
echo ========================================
pause

