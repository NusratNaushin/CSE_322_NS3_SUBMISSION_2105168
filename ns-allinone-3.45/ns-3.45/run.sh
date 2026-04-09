# ./ns3 run scratch/renoJtest.cc > sunday_renoJ.txt
#  ./ns3 run scratch/tcpreno.cc > sunday_tcpreno.txt
#   ./ns3 run scratch/tcprenothroughput.cc > newrenoThrpt.txt
#   ./ns3 run scratch/renoJthroughput.cc > renoJThrpt.txt



#!/bin/bash

# WIRED
./ns3 run "wiredChecklist --varyParam=nodes --algorithm=reno"
./ns3 run "wiredChecklist --varyParam=nodes --algorithm=renoJ"
./ns3 run "wiredChecklist --varyParam=nodes --algorithm=renoJmod"

./ns3 run "wiredChecklist --varyParam=flows --algorithm=reno"
./ns3 run "wiredChecklist --varyParam=flows --algorithm=renoJ"
./ns3 run "wiredChecklist --varyParam=flows --algorithm=renoJmod"

./ns3 run "wiredChecklist --varyParam=packetRate --algorithm=reno"
./ns3 run "wiredChecklist --varyParam=packetRate --algorithm=renoJ"
./ns3 run "wiredChecklist --varyParam=packetRate --algorithm=renoJmod"

# WIRELESS
./ns3 run "wirelssChecklist --varyParam=nodes --algorithm=reno"
./ns3 run "wirelssChecklist --varyParam=nodes --algorithm=renoJ"
./ns3 run "wirelssChecklist --varyParam=nodes --algorithm=renoJmod"

./ns3 run "wirelssChecklist --varyParam=flows --algorithm=reno"
./ns3 run "wirelssChecklist --varyParam=flows --algorithm=renoJ"
./ns3 run "wirelssChecklist --varyParam=flows --algorithm=renoJmod"

./ns3 run "wirelssChecklist --varyParam=packetRate --algorithm=reno"
./ns3 run "wirelssChecklist --varyParam=packetRate --algorithm=renoJ"
./ns3 run "wirelssChecklist --varyParam=packetRate --algorithm=renoJmod"

./ns3 run "wirelssChecklist --varyParam=speed --algorithm=reno"
./ns3 run "wirelssChecklist --varyParam=speed --algorithm=renoJ"
./ns3 run "wirelssChecklist --varyParam=speed --algorithm=renoJmod"