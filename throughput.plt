set terminal pngcairo size 900,600 enhanced font 'Verdana,10'
set output 'throughput.png'
set title 'Throughput (Mbps) over time'
set xlabel 'Time (ms)'
set ylabel 'Throughput (Mbps)'
set grid
plot 'throughput.dat' using 1:2 with lines lw 2 title 'Throughput'
