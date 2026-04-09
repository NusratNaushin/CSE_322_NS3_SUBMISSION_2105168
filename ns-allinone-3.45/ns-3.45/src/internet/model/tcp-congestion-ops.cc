/*
 * Copyright (c) 2015 Natale Patriciello <natale.patriciello@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-only
 *
 */
#include "tcp-congestion-ops.h"
#include "ns3/log.h"
#include <cmath>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("TcpCongestionOps");

NS_OBJECT_ENSURE_REGISTERED(TcpCongestionOps);

TypeId
TcpCongestionOps::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::TcpCongestionOps").SetParent<Object>().SetGroupName("Internet");
    return tid;
}

TcpCongestionOps::TcpCongestionOps()
    : Object()
{
}

TcpCongestionOps::TcpCongestionOps(const TcpCongestionOps& other)
    : Object(other)
{
}

TcpCongestionOps::~TcpCongestionOps()
{
}

void
TcpCongestionOps::IncreaseWindow(Ptr<TcpSocketState> tcb, uint32_t segmentsAcked)
{
    NS_LOG_FUNCTION(this << tcb << segmentsAcked);
}

void
TcpCongestionOps::PktsAcked(Ptr<TcpSocketState> tcb, uint32_t segmentsAcked, const Time& rtt)
{
    NS_LOG_FUNCTION(this << tcb << segmentsAcked << rtt);
}

void
TcpCongestionOps::CongestionStateSet(Ptr<TcpSocketState> tcb,
                                     const TcpSocketState::TcpCongState_t newState)
{
    NS_LOG_FUNCTION(this << tcb << newState);
}

void
TcpCongestionOps::CwndEvent(Ptr<TcpSocketState> tcb, const TcpSocketState::TcpCAEvent_t event)
{
    NS_LOG_FUNCTION(this << tcb << event);
}

bool
TcpCongestionOps::HasCongControl() const
{
    return false;
}

void
TcpCongestionOps::CongControl(Ptr<TcpSocketState> tcb,
                              const TcpRateOps::TcpRateConnection& /* rc */,
                              const TcpRateOps::TcpRateSample& /* rs */)
{
    NS_LOG_FUNCTION(this << tcb);
}


NS_OBJECT_ENSURE_REGISTERED(TcpNewReno);

TypeId
TcpNewReno::GetTypeId()
{
    static TypeId tid = TypeId("ns3::TcpNewReno")
                            .SetParent<TcpCongestionOps>()
                            .SetGroupName("Internet")
                            .AddConstructor<TcpNewReno>();
    return tid;
}

TypeId
TcpRenoJ::GetTypeId(void)
{
    static TypeId tid = TypeId("ns3::TcpRenoJ")
                            .SetParent<TcpNewReno>()
                            .SetGroupName("Internet")
                            .AddConstructor<TcpRenoJ>();
    return tid;
}


TypeId
TcpRenoJModified::GetTypeId(void)
{
    static TypeId tid = TypeId("ns3::TcpRenoJModified")
                            .SetParent<TcpNewReno>()
                            .SetGroupName("Internet")
                            .AddConstructor<TcpRenoJModified>();
    return tid;
}


TcpNewReno::TcpNewReno()
    : TcpCongestionOps()
{
    NS_LOG_FUNCTION(this);
}

TcpNewReno::TcpNewReno(const TcpNewReno& sock)
    : TcpCongestionOps(sock)
{
    NS_LOG_FUNCTION(this);
}

TcpNewReno::~TcpNewReno()
{
}

TcpRenoJ::TcpRenoJ()
    : TcpNewReno(),
      m_lastPacketSize(0),
      m_lastRtt(Time::Max()),
      m_eqB(0),
      m_baseRtt(Time::Max())
{
    NS_LOG_FUNCTION(this);
}

TcpRenoJ::TcpRenoJ(const TcpRenoJ& sock)
    : TcpNewReno(sock),
      m_lastPacketSize(0),
      m_lastRtt(Time::Max()),
      m_eqB(0),
      m_baseRtt(Time::Max())
{
    NS_LOG_FUNCTION(this);
}

TcpRenoJ::~TcpRenoJ()
{
}

TcpRenoJModified::TcpRenoJModified()
    : TcpRenoJ()
{
    NS_LOG_FUNCTION(this);
}

TcpRenoJModified::TcpRenoJModified(const TcpRenoJModified& sock)
    : TcpRenoJ(sock)
{
    NS_LOG_FUNCTION(this);
}

TcpRenoJModified::~TcpRenoJModified()
{
}

void
TcpRenoJ::PktsAcked(Ptr<TcpSocketState> tcb,
                    uint32_t segmentsAcked,
                    const Time& rtt)
{
    if (rtt.IsZero() || segmentsAcked == 0)
        return;

    uint32_t currentSize = segmentsAcked * tcb->m_segmentSize;

    if (m_baseRtt == Time::Max() || rtt < m_baseRtt)
        m_baseRtt = rtt;

    if (m_lastRtt != Time::Max())
    {
        double deltaRtt = rtt.GetSeconds() - m_lastRtt.GetSeconds();
        if (deltaRtt > 0)                                                                       // eta ekhane ki hobe bujhtesi na eta pore dekha lagbe etar logic ta
        {
            double totalBytes =(double)(currentSize + m_lastPacketSize);  //(L1++L2))
            m_eqB = totalBytes / deltaRtt;  // (L1+L2)/(R1-R2)
        }
    }

    m_lastPacketSize = currentSize;
    m_lastRtt        = rtt;
}




uint32_t
TcpNewReno::SlowStart(Ptr<TcpSocketState> tcb, uint32_t segmentsAcked)
{
    NS_LOG_FUNCTION(this << tcb << segmentsAcked);

    if (segmentsAcked >= 1)
    {
        tcb->m_cWnd += tcb->m_segmentSize;
        NS_LOG_INFO("In SlowStart, updated to cwnd " << tcb->m_cWnd
                    << " ssthresh " << tcb->m_ssThresh);
        return segmentsAcked - 1;
    }

    return 0;
}

uint32_t
TcpRenoJ::SlowStart(Ptr<TcpSocketState> tcb, uint32_t segmentsAcked)
{
    NS_LOG_FUNCTION(this << tcb << segmentsAcked);

    if (segmentsAcked >= 1)
    {
        uint32_t currentCwnd = tcb->m_cWnd.Get();     
        uint32_t ssthresh    = tcb->m_ssThresh.Get();
        uint32_t mss         = tcb->m_segmentSize;

        uint32_t maxReasonableSsthresh = 60 * mss;
        if (ssthresh > maxReasonableSsthresh)
        {
            tcb->m_cWnd += mss;    // ssthresh er value beshi hoye gele amra normal slow start e jai
            return segmentsAcked - 1;
        }

        double S    = (double)(ssthresh + mss); // paper er S
        double half = S / 2.0; //midpoint eita jei obdi slow start thakbe and then smoothening

        uint32_t newCwnd;   

        if ((double)currentCwnd < half)
        {
            newCwnd = currentCwnd + mss;   // currentwindow half er kom 2^x
        }
        else //midpoint paar hoise gele smoothening start hobe 2^x er upor base kore 
        {
            double x        = std::log2((double)currentCwnd / (double)mss);  //
            double Sover4 = S / 4.0;
            double target   = S - Sover4 * std::pow(2.0, -x);

            if (target < (double)currentCwnd || target > (double)ssthresh)    // jodi smooething function emon kono value dey je sheita ssthresh kei exceed kore jay 
                                                                            // or currentwindow er cheye kom hoye jay taile to labh nai tai  abaro mss add
            {
                newCwnd = currentCwnd + mss;
            }
            else
            {
                newCwnd = static_cast<uint32_t>(target);  // smooething function theke pawa value
                newCwnd = std::min(newCwnd, ssthresh);   // smootheninf fn er value ar ssthresh er moddhe jeta choto sheta nibo karon  sstresh ke exceed kora jabe na 
                newCwnd = std::max(newCwnd, currentCwnd); // smoothening function er value currentwindow er cheye kom hole to labh nai tai duitar moddhe jeita max sheita nbo 
            }
        }

        tcb->m_cWnd = newCwnd;
        return segmentsAcked - 1;
    }

    return 0;
}

uint32_t 
TcpRenoJModified::SlowStart(Ptr<TcpSocketState> tcb, uint32_t segmentsAcked)
{
        NS_LOG_FUNCTION(this << tcb  << segmentsAcked);

        if (segmentsAcked >= 1){                

            uint32_t currentCwnd = tcb->m_cWnd.Get();   
            uint32_t ssthresh = tcb->m_ssThresh.Get();
            uint32_t mss = tcb->m_segmentSize;
            
            
            //idea hocche jaar rtt beshi she ektu beshi priority pabe
            // cause jaar rtt beshi taar to time behsi lagtese next ack pete 
            //taijonne amra or window size ta barate chai jate bechara ekbaeri ektu beshi kore patahtae pare


            double rtt_priority  = 1.0;


            if (m_baseRtt != Time::Max() && m_lastRtt != Time::Max() && m_baseRtt.GetSeconds() > 0)  // bsertt bolte bujhay base rtt jeta connection er shuru te pawa rtt seta and last rtt jeta last packet er rtt seta duita thik thak vabe measure hoyeche kina and base rtt zero na kina check korchi
            {
                rtt_priority = m_lastRtt.GetSeconds() / m_baseRtt.GetSeconds();   // asha jawar time er upor base korei to priority set kora hocche 
                rtt_priority = std::min(1.5, std::max(1.0, rtt_priority));  // priority er ekta limit kore dlm 
            }
            

            //ebbare dynamic midpoint 

            double midpoint_ratio = 0.5; //eta deafult arki ager mtn 
            //jodi bw kom hoy tahle pore mdipoitn agei start korbo soo

            if(m_eqB < 10000){       // eqB kom mane 
                                    // bw kom tai ei becharar jonne ektu agei smooth kora start korle bhalo naile khub tatari midpoint e chole jabe 
                midpoint_ratio = 0.4;
            }

            double S    = (double)(ssthresh + mss);
            double dynamic_midpoint = S * midpoint_ratio;  //new mid 

            uint32_t newCwnd;

            if((double)currentCwnd < dynamic_midpoint)   // jodi cwnd 
            {
                newCwnd = currentCwnd + static_cast<uint32_t>(mss * rtt_priority);  // ager mtn e slow start but yep ebar hocche rtt priority inujai cwnd barbe 
            }
            else
            {
                double x        = std::log2((double)currentCwnd / (double)mss);  //  ar miD paar hoye gele smoothening start hobe 2^x er upor base kore
                double Sover4 = S / 4.0; 
                double target   = S - Sover4 * std::pow(2.0, -x);

                if (target < (double)currentCwnd || target > (double)ssthresh)
                {
                    newCwnd = currentCwnd + static_cast<uint32_t>(mss * rtt_priority);
                }
                else
                {
                   uint32_t difference = static_cast<uint32_t>(target) - currentCwnd;
                   newCwnd =currentCwnd + static_cast<uint32_t>(difference * rtt_priority);
                   newCwnd = std::min(newCwnd, ssthresh);
                   newCwnd = std::max(newCwnd, currentCwnd);
                }
            }


            tcb->m_cWnd = newCwnd;
            return segmentsAcked - 1;

        }   

        return 0;

}

void
TcpNewReno::CongestionAvoidance(Ptr<TcpSocketState> tcb, uint32_t segmentsAcked)
{
    NS_LOG_FUNCTION(this << tcb << segmentsAcked);

    if (segmentsAcked > 0)
    {
        double adder =
            static_cast<double>(tcb->m_segmentSize * tcb->m_segmentSize) / tcb->m_cWnd.Get();
        adder = std::max(1.0, adder);
        tcb->m_cWnd += static_cast<uint32_t>(adder);
        NS_LOG_INFO("In CongAvoid, updated to cwnd " << tcb->m_cWnd
                    << " ssthresh " << tcb->m_ssThresh);
    }
}

void
TcpNewReno::IncreaseWindow(Ptr<TcpSocketState> tcb, uint32_t segmentsAcked)
{
    NS_LOG_FUNCTION(this << tcb << segmentsAcked);

    if (tcb->m_cWnd < tcb->m_ssThresh)
        segmentsAcked = SlowStart(tcb, segmentsAcked);

    if (tcb->m_cWnd >= tcb->m_ssThresh)
        CongestionAvoidance(tcb, segmentsAcked);
}


void 
TcpRenoJ::IncreaseWindow(Ptr<TcpSocketState> tcb, uint32_t segmentsAcked)
{
    NS_LOG_FUNCTION(this << tcb << segmentsAcked);

    if (tcb->m_ssThresh.Get() > 55 * tcb->m_segmentSize)
        tcb->m_ssThresh = 30 * tcb->m_segmentSize; // 21 theke 56 er majhamajhi

    if (tcb->m_cWnd < tcb->m_ssThresh)
        segmentsAcked = SlowStart(tcb, segmentsAcked);

    if (tcb->m_cWnd >= tcb->m_ssThresh)
        CongestionAvoidance(tcb, segmentsAcked);
}

void 
TcpRenoJModified::IncreaseWindow(Ptr<TcpSocketState> tcb, uint32_t segmentsAcked)
{

    NS_LOG_FUNCTION(this << tcb << segmentsAcked);


    if(tcb->m_ssThresh.Get() > 56 * tcb->m_segmentSize){
        tcb->m_ssThresh = 30 * tcb->m_segmentSize; // 21 theke 56 er majhamajhi
    }

    if (tcb->m_cWnd < tcb->m_ssThresh){
        segmentsAcked = SlowStart(tcb, segmentsAcked);
    }


    if (tcb->m_cWnd >= tcb->m_ssThresh){
        CongestionAvoidance(tcb, segmentsAcked);
    }
}



std::string TcpNewReno::GetName() const { return "TcpNewReno"; }
std::string TcpRenoJ::GetName()   const { return "TcpRenoJ"; }
std::string TcpRenoJModified::GetName()   const { return "TcpRenoJModified"; }


uint32_t
TcpNewReno::GetSsThresh(Ptr<const TcpSocketState> state, uint32_t bytesInFlight)
{
    NS_LOG_FUNCTION(this << state << bytesInFlight);
    return std::max(2 * state->m_segmentSize, bytesInFlight / 2);
}

uint32_t
TcpRenoJ::GetSsThresh(Ptr<const TcpSocketState> state,
                      uint32_t bytesInFlight)
{
    if (m_eqB > 0 && m_baseRtt != Time::Max())
    {
        double   ssthresh = m_eqB * m_baseRtt.GetSeconds();
        uint32_t minVal   = 21 * state->m_segmentSize;
        uint32_t maxVal   = 56 * state->m_segmentSize;
        uint32_t result   = static_cast<uint32_t>(ssthresh);
        result = std::max(result, minVal);
        result = std::min(result, maxVal);
        return result;
    }

    return std::max(2 * state->m_segmentSize, bytesInFlight / 2);
}

uint32_t
TcpRenoJModified::GetSsThresh(Ptr<const TcpSocketState> state,
                      uint32_t bytesInFlight){


    // eita rakhlam renoJ er motoni
    if (m_eqB > 0 && m_baseRtt != Time::Max())
    {
        double   ssthresh = m_eqB * m_baseRtt.GetSeconds();
        uint32_t minVal   = 21 * state->m_segmentSize;
        uint32_t maxVal   = 56 * state->m_segmentSize;
        uint32_t result   = static_cast<uint32_t>(ssthresh);
        result = std::max(result, minVal);
        result = std::min(result, maxVal);
        return result;
    }

    return std::max(2 * state->m_segmentSize, bytesInFlight / 2);

}


void
TcpRenoJ::CongestionStateSet(Ptr<TcpSocketState> tcb,
                              const TcpSocketState::TcpCongState_t newState)
{
    if (newState == TcpSocketState::CA_OPEN || newState == TcpSocketState::CA_LOSS)
    {
        m_lastRtt        = Time::Max();
        m_lastPacketSize = 0;
        m_eqB            = 0;
    }
}



Ptr<TcpCongestionOps> TcpNewReno::Fork() { return CopyObject<TcpNewReno>(this); }
Ptr<TcpCongestionOps> TcpRenoJ::Fork()   { return CopyObject<TcpRenoJ>(this); }
Ptr<TcpCongestionOps> TcpRenoJModified::Fork()   { return CopyObject<TcpRenoJModified>(this); }

} // namespace ns3