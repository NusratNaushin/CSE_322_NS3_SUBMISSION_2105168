#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"

using namespace ns3;

int main(int argc, char *argv[])
{
    Config::SetDefault("ns3::TcpSocket::SegmentSize", UintegerValue(1024));
    Config::SetDefault("ns3::TcpSocket::InitialSlowStartThreshold", UintegerValue(30 * 1024));


    Config::SetDefault("ns3::TcpL4Protocol::SocketType", TypeIdValue(TcpRenoJ::GetTypeId()));



    NodeContainer nodes;
    nodes.Create(6);

    Ptr<Node> s2 = nodes.Get(0);
    Ptr<Node> s4 = nodes.Get(1);
    Ptr<Node> r0 = nodes.Get(2);
    Ptr<Node> r1 = nodes.Get(3);
    Ptr<Node> r3 = nodes.Get(4);
    Ptr<Node> r5 = nodes.Get(5);

    InternetStackHelper stack;
    stack.Install(nodes);

    PointToPointHelper access;
    access.SetDeviceAttribute("DataRate", StringValue("15Mbps"));
    access.SetChannelAttribute("Delay", StringValue("1ms"));

    PointToPointHelper bottleneck;
    bottleneck.SetDeviceAttribute("DataRate", StringValue("1.5Mbps"));
    bottleneck.SetChannelAttribute("Delay", StringValue("10ms"));
    bottleneck.SetQueue("ns3::DropTailQueue", "MaxSize", StringValue("27p"));

    NetDeviceContainer d_s2_r0 = access.Install(s2, r0);
    NetDeviceContainer d_s4_r0 = access.Install(s4, r0);
    NetDeviceContainer d_r0_r1 = bottleneck.Install(r0, r1);
    NetDeviceContainer d_r1_r3 = access.Install(r1, r3);
    NetDeviceContainer d_r1_r5 = access.Install(r1, r5);

    Ipv4AddressHelper ipv4;

    ipv4.SetBase("10.1.1.0", "255.255.255.0");
    Ipv4InterfaceContainer i_s2_r0 = ipv4.Assign(d_s2_r0);

    ipv4.SetBase("10.1.2.0", "255.255.255.0");
    Ipv4InterfaceContainer i_s4_r0 = ipv4.Assign(d_s4_r0);

    ipv4.SetBase("10.1.3.0", "255.255.255.0");
    Ipv4InterfaceContainer i_r0_r1 = ipv4.Assign(d_r0_r1);

    ipv4.SetBase("10.1.4.0", "255.255.255.0");
    Ipv4InterfaceContainer i_r1_r3 = ipv4.Assign(d_r1_r3);

    ipv4.SetBase("10.1.5.0", "255.255.255.0");
    Ipv4InterfaceContainer i_r1_r5 = ipv4.Assign(d_r1_r5);

    Ipv4GlobalRoutingHelper::PopulateRoutingTables();

    uint16_t port1 = 5000;
    uint16_t port2 = 5001;

    BulkSendHelper source1("ns3::TcpSocketFactory",
                           InetSocketAddress(i_r1_r3.GetAddress(1), port1));
    source1.SetAttribute("MaxBytes", UintegerValue(0));

    ApplicationContainer app1 = source1.Install(s2);
    app1.Start(Seconds(1.0));
    app1.Stop(Seconds(500.0));

    BulkSendHelper source2("ns3::TcpSocketFactory",
                           InetSocketAddress(i_r1_r5.GetAddress(1), port2));
    source2.SetAttribute("MaxBytes", UintegerValue(0));

    ApplicationContainer app2 = source2.Install(s4);
    app2.Start(Seconds(1.0));
    app2.Stop(Seconds(500.0));

    PacketSinkHelper sink1("ns3::TcpSocketFactory",
                           InetSocketAddress(Ipv4Address::GetAny(), port1));

    ApplicationContainer sinkApp1 = sink1.Install(r3);
    sinkApp1.Start(Seconds(0.0));
    sinkApp1.Stop(Seconds(500.0));

    PacketSinkHelper sink2("ns3::TcpSocketFactory",
                           InetSocketAddress(Ipv4Address::GetAny(), port2));

    ApplicationContainer sinkApp2 = sink2.Install(r5);
    sinkApp2.Start(Seconds(0.0));
    sinkApp2.Stop(Seconds(500.0));

    AsciiTraceHelper ascii;
    access.EnableAsciiAll(ascii.CreateFileStream("friendlinessJ.tr"));
    bottleneck.EnableAsciiAll(ascii.CreateFileStream("friendlinessJ.tr"));

    Simulator::Stop(Seconds(500.0));
    Simulator::Run();
    Simulator::Destroy();
}