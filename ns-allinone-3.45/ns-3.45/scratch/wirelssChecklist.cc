
#include "ns3/flow-monitor-module.h"
#include "ns3/applications-module.h"
#include "ns3/core-module.h"
#include "ns3/energy-module.h"
#include "ns3/internet-module.h"
#include "ns3/mobility-module.h"
#include "ns3/network-module.h"
#include "ns3/ssid.h"
#include "ns3/wifi-module.h"
#include "ns3/yans-wifi-helper.h"

#include <fstream>
#include <string>
#include <vector>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("wirelessCheckList");

int
main(int argc, char *argv[])
{
    // parametre gula nicchi

    std::string varyParam = "nodes"; // ekhane command line diye change kora jabe checklist onujai

    uint32_t nWifi = 20;
    uint32_t nFlows = 10;
    uint32_t packetRate = 100;
    double nodeSpeed = 5.0;
    double simulationTime = 20.0;
    bool tracing = false;
    std::string algorithm = "reno";

    CommandLine cmd(__FILE__);
    cmd.AddValue("varyParam", "Parameter to vary: nodes, flows, packetRate, speed", varyParam);
    cmd.AddValue("nWifi", "Number of WiFi station nodes", nWifi);
    cmd.AddValue("nFlows", "Number of TCP flows", nFlows);
    cmd.AddValue("packetRate", "Packet rate in packets per second", packetRate);
    cmd.AddValue("nodeSpeed", "Speed of nodes in m/s", nodeSpeed);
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


    // checklist onujai varaition lists

    std::vector<uint32_t> nodeList = {20, 30, 40, 60, 80, 100};

    std::vector<uint32_t> flowList = {10, 20, 30, 40, 50};

    std::vector<uint32_t> packetRateList = {100, 200, 300, 400, 500};

    std::vector<double> speedList = {5.0, 10.0, 15.0, 20.0, 25.0};

    // ebare kon param very korbo shetar jonne ekta variable nebo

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
    else if (varyParam == "speed")
    {
        paramValues = speedList;
    }
    else
    {
        NS_ABORT_IF(true); // Invalid parameter
    }

    // ekhon ekta csv file nebo jetay result gulo store korbo

    std::string outFile = algorithm+"_" + varyParam + ".csv";
    std::ofstream csv(outFile);
    csv << varyParam << ",Throughput(Kbps),AvgDelay(ms),PDR(%),DropRatio(%),Energy(J)\n";

    std::cout << "\n===== Varying: " << varyParam << " =====\n";
    std::cout << std::left << std::setw(10) << varyParam << std::setw(18) << "Throughput(Kbps)"
              << std::setw(16) << "AvgDelay(ms)" << std::setw(10) << "PDR(%)" << std::setw(12)
              << "Drop(%)" << std::setw(12) << "Energy(J)"
              << "\n"
              << std::string(78, '-') << "\n";

Config::SetDefault("ns3::TcpSocket::InitialSlowStartThreshold",
                   UintegerValue(30 * 536));    // 
Config::SetDefault("ns3::TcpSocket::SegmentSize", UintegerValue(1024));

    for (double paramVal : paramValues)
    {
        RngSeedManager::SetSeed(42);
        RngSeedManager::SetRun(static_cast<uint64_t>(paramVal));

        Simulator::Destroy();

        if (varyParam == "nodes")
        {
            nWifi = static_cast<uint32_t>(paramVal);
            nFlows = nWifi;

        }
        else if (varyParam == "flows")
        {
            nFlows = static_cast<uint32_t>(paramVal);

        }
        else if (varyParam == "packetRate")
        {
            packetRate = static_cast<uint32_t>(paramVal);
        }
        else if (varyParam == "speed")
        {
            nodeSpeed = paramVal;
        }


    // node banai

    NodeContainer wifiStaNodes;
    wifiStaNodes.Create(nWifi);

    NodeContainer wifiApNode;
    wifiApNode.Create(1);

    // third.cc er moton wifi setup
    YansWifiChannelHelper channel = YansWifiChannelHelper::Default();
    YansWifiPhyHelper phy;
    phy.SetChannel(channel.Create());

    WifiHelper wifi;
    wifi.SetStandard(WIFI_STANDARD_80211b);
    wifi.SetRemoteStationManager("ns3::AarfWifiManager");

    WifiMacHelper mac;
    Ssid ssid = Ssid("ns-3-ssid");

    mac.SetType("ns3::StaWifiMac", "Ssid", SsidValue(ssid), "ActiveProbing", BooleanValue(false));
    NetDeviceContainer staDevices = wifi.Install(phy, mac, wifiStaNodes);

    mac.SetType("ns3::ApWifiMac", "Ssid", SsidValue(ssid));
    NetDeviceContainer apDevices = wifi.Install(phy, mac, wifiApNode);

    // mobile tai mobilty add kora labeee
            double areaSize = 100;

// if (varyParam == "nodes")
// {
//     areaSize = 100 + (nWifi / 20.0) * 100;
// }
    MobilityHelper mobility;

    mobility.SetPositionAllocator("ns3::RandomRectanglePositionAllocator",
                                  "X",
                                  StringValue("ns3::UniformRandomVariable[Min=0|Max=" + std::to_string(areaSize) + "]"),
                                  "Y",
                                  StringValue("ns3::UniformRandomVariable[Min=0|Max=" + std::to_string(areaSize) + "]"));

    std::ostringstream speedStr;
    speedStr << "ns3::ConstantRandomVariable[Constant=" << nodeSpeed << "]";
    mobility.SetMobilityModel("ns3::RandomWalk2dMobilityModel",
                              "Speed",
                              StringValue(speedStr.str()),
                              "Bounds",
                              RectangleValue(Rectangle(0, areaSize, 0, areaSize)));
    mobility.Install(wifiStaNodes);
    mobility.SetMobilityModel("ns3::ConstantPositionMobilityModel");
    Ptr<ListPositionAllocator> apPos = CreateObject<ListPositionAllocator>();
    apPos->Add(Vector(areaSize / 2  , areaSize / 2    , 0.0));
    mobility.SetPositionAllocator(apPos);
    mobility.Install(wifiApNode);

    BasicEnergySourceHelper energySourceHelper;

    energySourceHelper.Set("BasicEnergySourceInitialEnergyJ", DoubleValue(100.0));
    ns3::energy::EnergySourceContainer sources = energySourceHelper.Install(wifiStaNodes);

    WifiRadioEnergyModelHelper radioEnergyHelper;
    radioEnergyHelper.Set("TxCurrentA", DoubleValue(0.0174));
    radioEnergyHelper.Set("RxCurrentA", DoubleValue(0.0197));
    radioEnergyHelper.Install(staDevices, sources);

    InternetStackHelper stack;
    stack.Install(wifiApNode);
    stack.Install(wifiStaNodes);

    Ipv4AddressHelper address;
    address.SetBase("10.1.1.0", "255.255.255.0");
    address.Assign(staDevices);
    Ipv4InterfaceContainer apInterface = address.Assign(apDevices);

    Ipv4GlobalRoutingHelper::PopulateRoutingTables();

            uint16_t basePort = 5000;
        uint32_t pktSize  = 1024;
        double   dataRate = static_cast<double>(packetRate) * pktSize * 8.0;
        uint32_t actualFlows = std::min(nFlows, nWifi);
        
    for (uint32_t i = 0; i < actualFlows ; i++)
    {
        uint16_t port = basePort + i;

        PacketSinkHelper sinkHelper("ns3::TcpSocketFactory",
                                    InetSocketAddress(Ipv4Address::GetAny(), port));
        ApplicationContainer sinkApp = sinkHelper.Install(wifiApNode.Get(0));
        sinkApp.Start(Seconds(0.0));
        sinkApp.Stop(Seconds(simulationTime));

        OnOffHelper sender("ns3::TcpSocketFactory",
                           InetSocketAddress(apInterface.GetAddress(0), port));
        sender.SetAttribute("OnTime", StringValue("ns3::ConstantRandomVariable[Constant=1]"));
        sender.SetAttribute("OffTime", StringValue("ns3::ConstantRandomVariable[Constant=0]"));
        sender.SetAttribute("DataRate", DataRateValue(DataRate(static_cast<uint64_t>(dataRate))));
        sender.SetAttribute("PacketSize", UintegerValue(pktSize));

        ApplicationContainer sourceApp = sender.Install(wifiStaNodes.Get(i % nWifi));
        sourceApp.Start(Seconds(1.0 + i * 0.05));
        sourceApp.Stop(Seconds(simulationTime));
    }

    if (tracing)
    {
        phy.SetPcapDataLinkType(WifiPhyHelper::DLT_IEEE802_11_RADIO);
        phy.EnablePcap("wireless-renoj", apDevices.Get(0));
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

    double totalEnergy = 0.0;
    for (auto iter = sources.Begin(); iter != sources.End(); ++iter)
    {
        totalEnergy += 100.0 - (*iter)->GetRemainingEnergy();
    }

    double avgDelay = (flowCount > 0) ? (totalDelay / flowCount) * 1000.0 : 0.0;
    double pdr = (totalTxPkts > 0) ? (totalRxPkts / totalTxPkts) * 100.0 : 0.0;
    double dropRatio = (totalTxPkts > 0) ? (totalDropPkts / totalTxPkts) * 100.0 : 0.0;

    // Print
    std::cout << std::setw(10) << paramVal << std::setw(18) << totalThroughput << std::setw(16)
              << avgDelay << std::setw(10) << pdr << std::setw(12) << dropRatio << std::setw(12)
              << totalEnergy << "\n";

    // CSV save
    csv << paramVal << "," << totalThroughput << "," << avgDelay << "," << pdr << "," << dropRatio
        << "," << totalEnergy << "\n";

    Simulator::Destroy();

    }
    
csv.close();
std::cout << "\nResults saved → " << outFile << "\n";
return 0;
}
