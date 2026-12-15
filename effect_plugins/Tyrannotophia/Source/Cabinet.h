#pragma once
#include "Amp.h"

namespace tyr
{
struct Impulse
{
    juce::AudioBuffer<float> samples;
    double rate = 0;
};

// Latest-value triple buffer. Producer owns writeSlot and reclaims old
// buffers there. The audio thread only moves buffers into JUCE's loader.
class ImpulseMailbox
{
    Impulse slots[3];
    static constexpr int ready = 4;
    std::atomic<int> middle{1};
    int writeSlot = 0, readSlot = 2;
public:
    void publish(Impulse&& ir)
    {
        slots[writeSlot] = std::move(ir);
        writeSlot = middle.exchange(writeSlot | ready) & ~ready;
    }
    Impulse* consume()
    {
        if (!(middle.load() & ready)) return nullptr;
        readSlot = middle.exchange(readSlot) & ~ready;
        return &slots[readSlot];
    }
};

class Cabinet
{
    using Conv = juce::dsp::Convolution;
    using Buffer = juce::AudioBuffer<float>;
    juce::dsp::ConvolutionMessageQueue queue;
    Conv vintage{queue}, heavy{queue}, user{Conv::NonUniform{256},queue};
    Buffer a,b,u;
    struct Mic
    {
        Pole body, edge, cap;
        float run(float x, float type, float position, float distance, float kBody, float kEdge, float kCap)
        {
            const float lo = body.low(x,kBody);
            const float high = edge.high(x,kEdge);
            const float top = cap.high(x,kCap);
            const float dynamic = x + .4f*high-.18f*lo;
            const float large = x + .28f*lo-.1f*top;
            const float ribbon = x + .17f*lo-.38f*high-.17f*top;
            const float colour = type < 1 ? mix(dynamic,large,type) : mix(large,ribbon,type-1);
            return colour + (.19f-.042f*distance)*lo - .054f*position*high
                          - (.018f*distance+.011f*position)*top;
        }
    };
    struct Cut
    {
        float z=0;
        float low(float x,float k)
        {
            const float v=(x-z)*k;
            const float y=z+v;
            z=y+v;
            return y;
        }
    };
    struct Channel
    {
        Mic mics[2];
        Cut hp,lp;
    } channels[2];
    float kBody=0, kEdge=0, kCap=0;
    bool supplied = false;
    int settling=0, transition=0;
    juce::SmoothedValue<float> externalMix;

    // Original 4x12 model. Generate a causal impulse from baffle reflections,
    // closed-box resonance, cone break-up modes and a steep top-end rolloff.
    static Buffer makeIR(double sr, bool dark)
    {
        using Coeff = juce::dsp::IIR::Coefficients<double>;
        Buffer ir(1,juce::roundToInt(sr*.048));
        ir.clear();
        auto* x = ir.getWritePointer(0);
        x[0] = .77f;
        auto tap = [&](double ms,float v){ x[juce::roundToInt(sr*ms*.001)] += v; };
        tap(.19,-.105f); tap(.38,.122f); tap(.63,.086f); tap(1.13,-.084f);
        tap(1.68,.065f); tap(2.46,-.042f); tap(3.29,.026f);
        auto apply = [&](Coeff::Ptr c)
        {
            juce::dsp::IIR::Filter<double> filter(c);
            for (int i=0; i<ir.getNumSamples(); ++i)
                x[i] = (float)filter.processSample(x[i]);
        };
        auto peak = [&](double hz,double q,double db)
        {
            apply(Coeff::makePeakFilter(sr,hz,q,juce::Decibels::decibelsToGain(db)));
        };
        apply(Coeff::makeHighPass(sr, dark ? 66 : 78, .78));
        peak(dark ? 99 : 113,1.65,dark ? 5.4 : 4.4);
        peak(210,1.05,dark ? 1.2 : -1);
        peak(365,2.7,-3.6);
        peak(570,3.1,2.5);
        peak(745,2.1,-4.3);
        peak(1120,2.3,dark ? 1 : 3.6);
        peak(1460,5,-4.5);
        peak(1820,3.3,3.2);
        peak(2210,4.2,-3.2);
        peak(dark ? 2540 : 2770,3.8,dark ? 2.6 : 5.6);
        peak(3220,5,-5.4);
        peak(3790,4,dark ? 1.6 : 4.5);
        peak(4180,6,-3);
        peak(4720,4,2);
        apply(Coeff::makeLowPass(sr,dark ? 4550 : 5150,.74));
        apply(Coeff::makeLowPass(sr,5600,.61));
        apply(Coeff::makeLowPass(sr,7400,.62));
        return ir;
    }
    void acceptIR()
    {
        if (auto* result=mailbox.consume())
        {
            supplied = result->rate > 0;
            if (supplied)
            {
                // JUCE fades from a unit impulse on its first live load.
                // Keep the internal speakers audible until that fade ends.
                if (user.getCurrentIRSize()<=1) settling=transition;
                user.loadImpulseResponse(std::move(result->samples),result->rate,
                    Conv::Stereo::yes,Conv::Trim::no,Conv::Normalise::yes);
            }
        }
    }
public:
    ImpulseMailbox mailbox;
    void prepare(float sr,int n)
    {
        const juce::dsp::ProcessSpec spec{sr,(juce::uint32)n,2};
        vintage.loadImpulseResponse(makeIR(sr,false),sr,Conv::Stereo::no,Conv::Trim::no,Conv::Normalise::no);
        heavy.loadImpulseResponse(makeIR(sr,true),sr,Conv::Stereo::no,Conv::Trim::no,Conv::Normalise::no);
        acceptIR();
        vintage.prepare(spec); heavy.prepare(spec); user.prepare(spec);
        transition=juce::roundToInt(sr*.055);
        settling=0;
        for (auto* buf:{&a,&b,&u}) buf->setSize(2,n);
        kBody=pole(265,sr); kEdge=pole(1700,sr); kCap=pole(3700,sr);
        externalMix.reset(sr,.025);
    }
    void reset()
    {
        for (auto& c:channels) c={};
        vintage.reset(); heavy.reset(); user.reset();
        externalMix.setCurrentAndTargetValue(supplied && !settling && user.getCurrentIRSize()>1 ? 1.f : 0.f);
    }
    void run(Block audio, const Values* curves)
    {
        acceptIR();
        auto convolve = [&](Conv& ir, Buffer& out)
        {
            auto dst=Block(out).getSubsetChannelBlock(0,audio.getNumChannels()).getSubBlock(0,audio.getNumSamples());
            ir.process(juce::dsp::ProcessContextNonReplacing<float>(audio,dst));
        };
        convolve(vintage,a);
        convolve(heavy,b);
        if (supplied || externalMix.getCurrentValue()>0) convolve(user,u);
        else u.clear();
        const bool loaded=supplied && user.getCurrentIRSize()>1;
        externalMix.setTargetValue(loaded && !settling ? 1.f : 0.f);
        if (loaded) settling=std::max(0,settling-(int)audio.getNumSamples());
        for (size_t i=0; i<audio.getNumSamples(); ++i)
        {
            const auto& v = curves[i];
            const float userMix = v[source]*externalMix.getNextValue();
            for (size_t c=0; c<audio.getNumChannels(); ++c)
            {
                auto& f = channels[c];
                float& x = audio.getChannelPointer(c)[i];
                const float cone = mix(a.getSample((int)c,(int)i),b.getSample((int)c,(int)i),.1f*v[speaker]);
                const float one=f.mics[0].run(cone,v[micA],v[posA],v[distA],kBody,kEdge,kCap);
                const float two=f.mics[1].run(cone,v[micB],v[posB],v[distB],kBody,kEdge,kCap);
                const float wet=mix(mix(one,two,v[blend]*.1f),u.getSample((int)c,(int)i)*2.f,userMix);
                x=mix(x,wet,v[cab]);
                x=mix(x,f.lp.low(x-f.hp.low(x,v[lowCut]),v[highCut]),v[eq]);
            }
        }
    }
};
}
