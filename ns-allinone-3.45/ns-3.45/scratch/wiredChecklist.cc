#include "ns3/applications-module.h"
#include "ns3/core-module.h"
#include "ns3/energy-module.h"
#include "ns3/flow-monitor-module.h"
#include "ns3/internet-module.h"
#include "ns3/mobility-module.h"
#include "ns3/network-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/ssid.h"
#include "ns3/wifi-module.h"
#include "ns3/yans-wifi-helper.h"

#include <fstream>
#include <string>
#include <vector>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("wiredCheckList");

int
main(int argc, char* argv[])
{
    std::string varyParam = "nodes"; // ekhane command line diye change kora jabe checklist onujai

    uint32_t nNodes = 20;
    uint32_t nFlows = 10;
    uint32_t packetRate = 100;
    double simulationTime = 20.0;
    bool tracing = false;
    std::string algorithm = "reno";

    CommandLine cmd(__FILE__);
    cmd.AddValue("varyParam", "Parameter to vary: nodes, flows, packetRate, speed", varyParam);
    cmd.AddValue("nNodes", "Number of nodes", nNodes);
    cmd.AddValue("nFlows", "Number of TCP flows", nFlows);
    cmd.AddValue("packetRate", "Packet rate in packets per second", packetRate);
    cmd.AddValue("simulationTime", "Total simulation time in seconds", simulationTime);
    cmd.AddValue("tracing", "Enable pcap tracing", tracing);
    cmd.AddValue("algorithm", "TCP algorithm to use: reno, renoJ, renoJmod", algorithm);
    cmd.Parse(argc, argv);

    if (algorithm == "reno")
    {
        Config::SetDefault("ns3::TcpL4Protocol::SocketType", TypeIdValue(TcpNewReno::GetTypeId()));
    }

    else if (algorithm == "renoJ")
    {
        Config::SetDefault("ns3::TcpL4Protocol::SocketType", TypeIdValue(TcpRenoJ::GetTypeId()));
    }

    else if (algorithm == "renoJmod")
    {
        Config::SetDefault("ns3::TcpL4Protocol::SocketType",
                           TypeIdValue(TcpRenoJModified::GetTypeId()));
    }

    Config::SetDefault("ns3::TcpSocket::InitialSlowStartThreshold", UintegerValue(30 * 536));

    Config::SetDefault("ns3::TcpSocket::SegmentSize", UintegerValue(1024));

    std::vector<uint32_t> nodeList = {20, 30, 40, 60, 80, 100};

    std::vector<uint32_t> flowList = {10, 20, 30, 40, 50};

    std::vector<uint32_t> packetRateList = {100, 200, 300, 400, 500};

    std::vector<double> paramValues;

    if (varyParam == "nodes")
    {
        paramValues = std::vector<double>(nodeList.begin(), nodeList.end());
    }
    else if (varyParam == "flows")
    {
        paramValues = std::vector<double>(flowList.begin(), flowList.end());
    }
    else if (varyParam == "packetRate")
    {
        paramValues = std::vector<double>(packetRateList.begin(), packetRateList.end());
    }

    else
    {
        NS_ABORT_IF(true); // Invalid parameter
    }

    std::string outFile = algorithm+"_Wired_" + varyParam + ".csv";
    std::ofstream csv(outFile);
    csv << varyParam << ",Throughput(Kbps),AvgDelay(ms),PDR(%),DropRatio(%)\n";

    std::cout << "\n===== Varying: " << varyParam << " =====\n";
   std::cout << std::left
          << std::setw(12) << varyParam
          << std::setw(22) << "Throughput(Kbps)"
          << std::setw(16) << "AvgDelay(ms)"
          << std::setw(10) << "PDR(%)"
          << std::setw(12) << "Drop(%)"
          << "\n"
          << std::string(72, '-') << "\n";

    for (double paramVal : paramValues)
    {
        RngSeedManager::SetSeed(1);
        RngSeedManager::SetRun(1);
        Simulator::Destroy(); // naile shob same ashe
        if (varyParam == "nodes")
        {
            nNodes = static_cast<uint32_t>(paramVal);
                    nFlows = nNodes;

        }
        else if (varyParam == "flows")
        {
            nFlows = static_cast<uint32_t>(paramVal);
            nNodes = nFlows;
        }
        else if (varyParam == "packetRate")
        {
            packetRate = static_cast<uint32_t>(paramVal);
        }

        NodeContainer senderNodes;
        senderNodes.Create(nNodes);

        NodeContainer routerNodes;
        routerNodes.Create(2);

        NodeContainer sinkNode;
        sinkNode.Create(1);




        PointToPointHelper accessLink;
        accessLink.SetDeviceAttribute("DataRate", StringValue("10Mbps"));
        accessLink.SetChannelAttribute("Delay", StringValue("1ms"));


        PointToPointHelper bottleneck;
        bottleneck.SetDeviceAttribute("DataRate", StringValue("1Mbps"));
        bottleneck.SetChannelAttribute("Delay", StringValue("10ms"));
        bottleneck.SetQueue("ns3::DropTailQueue", "MaxSize", StringValue("27p"));


        PointToPointHelper sinkLink;
        sinkLink.SetDeviceAttribute("DataRate", StringValue("10Mbps"));
        sinkLink.SetChannelAttribute("Delay", StringValue("1ms"));




        std::vector<NetDeviceContainer> senderDevices(nNodes);
        for (uint32_t i = 0; i < nNodes; ++i)
        {
            senderDevices[i] = accessLink.Install(senderNodes.Get(i), routerNodes.Get(0));
        }

        NetDeviceContainer d12 = bottleneck.Install(routerNodes.Get(0), routerNodes.Get(1));

        NetDeviceContainer d2sink = sinkLink.Install(routerNodes.Get(1), sinkNode.Get(0));


        InternetStackHelper stack;
        stack.Install(senderNodes);
        stack.Install(routerNodes);
        stack.Install(sinkNode);


        Ipv4AddressHelper ipv4;


        std::vector<Ipv4InterfaceContainer> senderInterfaces(nNodes);
        for (uint32_t i = 0; i < nNodes; ++i)
        {
            std::ostringstream subnet;
            subnet << "10.0." << i + 1 << ".0";
            ipv4.SetBase(subnet.str().c_str(), "255.255.255.252");
            senderInterfaces[i] = ipv4.Assign(senderDevices[i]);
        }


        
        ipv4.SetBase("10.2.1.0", "255.255.255.0");
        ipv4.Assign(d12);
 
        ipv4.SetBase("10.3.1.0", "255.255.255.0");
        Ipv4InterfaceContainer sinkIface = ipv4.Assign(d2sink);

        Ipv4GlobalRoutingHelper::PopulateRoutingTables();



        uint16_t basePort = 5000;
        uint32_t pktSize = 1024;
        double dataRate = static_cast<double>(packetRate) * pktSize * 8 ;

        uint32_t  actualFlows = std::min(nFlows, nNodes);

        for (uint32_t i = 0 ; i < actualFlows; i ++){


            uint16_t port = basePort + i;

            PacketSinkHelper sinkHelper("ns3::TcpSocketFactory",
                                      InetSocketAddress(Ipv4Address::GetAny(), port));
            ApplicationContainer sinkApp = sinkHelper.Install(sinkNode.Get(0));
            sinkApp.Start(Seconds(0.0));
            sinkApp.Stop(Seconds(simulationTime));

            OnOffHelper sender(
                "ns3::TcpSocketFactory",
                InetSocketAddress(sinkIface.GetAddress(1), port));
            sender.SetAttribute("OnTime",
                StringValue("ns3::ConstantRandomVariable[Constant=1]"));
            sender.SetAttribute("OffTime",
                StringValue("ns3::ConstantRandomVariable[Constant=0]"));
            sender.SetAttribute("DataRate",
                DataRateValue(DataRate(static_cast<uint64_t>(dataRate))));
            sender.SetAttribute("PacketSize", UintegerValue(pktSize));
 
            ApplicationContainer sourceApp =
                sender.Install(senderNodes.Get(i % nNodes));
            sourceApp.Start(Seconds(1.0 + i * 0.05));
            sourceApp.Stop(Seconds(simulationTime));
        }

        




        if (tracing)
        {
            AsciiTraceHelper ascii;
            bottleneck.EnableAsciiAll(ascii.CreateFileStream("wired_checklist.tr"));
            bottleneck.EnablePcapAll("wired_checklist", false);
        }

        // packet er ata pata janbo koita pochailo koita harailo

        FlowMonitorHelper flowmonHelper;
        Ptr<FlowMonitor> flowmonitor = flowmonHelper.InstallAll();
        Simulator::Stop(Seconds(simulationTime));
        Simulator::Run();

        flowmonitor->CheckForLostPackets();
        FlowMonitor::FlowStatsContainer flowStats = flowmonitor->GetFlowStats();

        double totalThroughput = 0.0;
        double totalDelay = 0.0;
        double totalTxPkts = 0.0;
        double totalRxPkts = 0.0;
        double totalDropPkts = 0.0;
        uint32_t flowCount = 0;

        for (auto& f : flowStats)
        {
            totalThroughput += f.second.rxBytes * 8.0 / (simulationTime - 1.0) / 1e3;
            if (f.second.rxPackets > 0)
            {
                totalDelay += f.second.delaySum.GetSeconds() / f.second.rxPackets;
            }
            totalTxPkts += f.second.txPackets;
            totalRxPkts += f.second.rxPackets;
            totalDropPkts += f.second.lostPackets;
            flowCount++;
        }


        double avgDelay = (flowCount > 0) ? (totalDelay / flowCount) * 1000.0 : 0.0;
        double pdr = (totalTxPkts > 0) ? (totalRxPkts / totalTxPkts) * 100.0 : 0.0;
        double dropRatio = (totalTxPkts > 0) ? (totalDropPkts / totalTxPkts) * 100.0 : 0.0;

        // Print
      std::cout << std::setw(12) << paramVal
          << std::setw(22) << totalThroughput
          << std::setw(16) << avgDelay
          << std::setw(10) << pdr
          << std::setw(12) << dropRatio
          << "\n";

        // CSV save
        csv << paramVal << "," << totalThroughput << "," << avgDelay << "," << pdr << ","
            << dropRatio << "\n";

        
    }

    csv.close();
    std::cout << "\nResults saved → " << outFile << "\n";
    return 0;
}