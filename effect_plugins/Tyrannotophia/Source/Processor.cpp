#include "Processor.h"
#include <juce_audio_formats/juce_audio_formats.h>

namespace tyr
{
using namespace juce;
static AudioProcessorValueTreeState::ParameterLayout layout()
{
    AudioProcessorValueTreeState::ParameterLayout result;
    for (auto& d:defs)
    {
        ParameterID id{d.id,1};
        if (!d.options)
            result.add(std::make_unique<AudioParameterFloat>(id,d.name,
                NormalisableRange<float>(d.lo,d.hi,d.step,d.skew),d.initial,
                AudioParameterFloatAttributes().withLabel(d.unit)));
        else if (*d.options)
            result.add(std::make_unique<AudioParameterChoice>(id,d.name,
                       StringArray::fromTokens(d.options,"|",""),(int)d.initial));
        else
            result.add(std::make_unique<AudioParameterBool>(id,d.name,d.initial>0));
    }
    return result;
}

Processor::Processor() : AudioProcessor(BusesProperties()
    .withInput("Input",AudioChannelSet::stereo(),true)
    .withOutput("Output",AudioChannelSet::stereo(),true)),state(*this,nullptr,"Tyrannotophia",layout())
{
    for (int i=0;i<Param::count;++i) raw[i]=state.getRawParameterValue(defs[i].id);
}

void Processor::change(Param key,float value)
{
    auto* q=state.getParameter(defs[key].id);
    q->beginChangeGesture();
    q->setValueNotifyingHost(q->convertTo0to1(value));
    q->endChangeGesture();
}

int Processor::presetIndex() const
{
    return jlimit(0,(int)std::size(presets)-1,(int)state.state.getProperty("preset",0));
}

void Processor::applyPreset(int i)
{
    if (!isPositiveAndBelow(i,(int)std::size(presets))) return;
    const auto& p=presets[i];
    Values v{};
    for (int j=0;j<Param::count;++j) v[j]=defs[j].initial;
    v[gain]=p.gain; v[bass]=p.bass; v[mid]=p.mid; v[treble]=p.treble;
    v[mass]=p.mass; v[grind]=p.grind; v[presence]=p.presence; v[master]=p.master;
    v[sag]=p.sag; v[tight]=p.tight; v[speaker]=p.speaker; v[blend]=p.blend;
    v[threshold]=p.threshold; v[release]=p.release; v[mode]=(float)p.mode; v[micB]=(float)p.micB;
    for (int j=gain;j<quality;++j) change((Param)j,v[j]);
    state.state.setProperty("preset",i,nullptr);
}

bool Processor::isBusesLayoutSupported(const BusesLayout& b) const
{
    auto s=b.getMainOutputChannelSet();
    return s==b.getMainInputChannelSet() && (s==AudioChannelSet::mono() || s==AudioChannelSet::stereo());
}

Values Processor::targets() const
{
    Values v;
    for (int i=0;i<Param::count;++i) v[i]=raw[i]->load();
    for (auto id:{input,output,threshold}) v[id]=Decibels::decibelsToGain(v[id]);
    v[attack]=-std::expm1(-3000.f/(v[attack]*rate));
    v[release]=-std::expm1(-1500.f/(v[release]*rate));
    for (auto id:{lowCut,highCut})
    {
        const float k=std::tan(MathConstants<float>::pi*std::min(.49f,v[id]/rate));
        v[id]=k/(1+k);
    }
    return v;
}

void Processor::prepareToPlay(double sr,int n)
{
    rate=(float)sr;
    capacity=jlimit(64,1024,n);
    signal.setSize(2,capacity);
    envelope.setSize(2,capacity);
    curves.resize((size_t)capacity);
    const int normal=standard.prepare(rate,capacity), high=ultra.prepare(rate,capacity);
    const int latency=std::max(normal,high);
    native.pad(latency-native.prepare(rate,capacity));
    standard.pad(latency-normal);
    ultra.pad(latency-high);
    dry.prepare(latency);
    setLatencySamples(latency);
    cabinet.prepare(rate,capacity);
    for (auto& ramp:ramps) ramp.reset(rate,.014);
    reset();
}

void Processor::reset()
{
    if (!capacity) return;
    for (auto& g:gates) g={};
    prime=0;
    dry.reset(); native.reset(); standard.reset(); ultra.reset(); cabinet.reset();
    const auto v=targets();
    for (int i=0;i<Param::count;++i) ramps[i].setCurrentAndTargetValue(v[i]);
    inputPeak=outputPeak=gateLevel=0.f;
}

void Processor::processBlock(AudioBuffer<float>& audio,MidiBuffer&) { render(audio,false); }
void Processor::processBlockBypassed(AudioBuffer<float>& audio,MidiBuffer&) { render(audio,true); }
void Processor::render(AudioBuffer<float>& audio,bool forceDry)
{
    ScopedNoDenormals guard;
    if (!capacity || !audio.getNumChannels() || !audio.getNumSamples()) return;
    auto v=targets();
    if (forceDry) v[bypass]=1;
    // Prime the inactive FIR and dynamics before an aligned crossfade.
    auto& enabled=ramps[oversamplingEnabled];
    // While fading to Off, keep the outgoing ratio. When starting from Off
    // prime only the requested path, never an inactive path's old history.
    if (enabled.getCurrentValue()==0 && !enabled.isSmoothing())
        ramps[quality].setCurrentAndTargetValue(v[quality]);
    else if (!v[oversamplingEnabled])
        v[quality]=ramps[quality].getTargetValue();
    const bool changingRate=enabled.getTargetValue()!=v[oversamplingEnabled];
    const bool changingRatio=ramps[quality].getTargetValue()!=v[quality];
    if (changingRate && !enabled.isSmoothing() && !v[oversamplingEnabled])
    {
        native.reset();
        prime=2*getLatencySamples()+(int)(rate*.008f);
    }
    if (v[oversamplingEnabled] && (changingRatio || (changingRate && !enabled.isSmoothing()))
        && !ramps[quality].isSmoothing())
    {
        (v[quality]>0 ? ultra : standard).reset();
        prime=2*getLatencySamples()+(int)(rate*.008f);
    }
    for (int i=0;i<Param::count;++i) ramps[i].setTargetValue(v[i]);
    for (int i=0;i<audio.getNumSamples();i+=capacity)
        processChunk(Block(audio).getSubBlock(i,std::min(capacity,audio.getNumSamples()-i)));
}

void Processor::processChunk(Block audio)
{
    const auto n=audio.getNumSamples(), nc=audio.getNumChannels();
    auto block=Block(signal).getSubsetChannelBlock(0,nc).getSubBlock(0,n);
    const auto& enabled=ramps[oversamplingEnabled];
    const bool off=enabled.getCurrentValue()<1 || enabled.isSmoothing();
    const bool on=enabled.getCurrentValue()>0 || enabled.isSmoothing();
    const bool normal=on && (ramps[quality].getCurrentValue()<1 || ramps[quality].isSmoothing());
    const bool high=on && (ramps[quality].getCurrentValue()>0 || ramps[quality].isSmoothing());
    float inMax=0,outMax=0,gateMax=0;
    for (size_t i=0;i<n;++i)
    {
        auto& v=curves[i];
        for (int j=0;j<Param::count;++j)
            v[j]=(j==quality || j==oversamplingEnabled) && prime>0 ? ramps[j].getCurrentValue() : ramps[j].getNextValue();
        if (prime>0) --prime;
        for (size_t c=0;c<nc;++c)
        {
            auto& sample=audio.getChannelPointer(c)[i];
            if (!std::isfinite(sample)) sample=0;
            const float x=sample*v[input];
            inMax=std::max(inMax,std::abs(x));
            block.getChannelPointer(c)[i]=x;
            const float env=gates[c].follow(x,v,rate);
            envelope.setSample((int)c,(int)i,env);
            gateMax=std::max(gateMax,env);
        }
    }
    if (off) native.run(block,curves.data());
    if (normal) standard.run(block,curves.data());
    if (high) ultra.run(block,curves.data());
    dry.run(audio);
    for (size_t c=0;c<nc;++c)
        for (size_t i=0;i<n;++i)
        {
            const float lo=normal ? standard.result.getSample((int)c,(int)i) : 0;
            const float hi=high ? ultra.result.getSample((int)c,(int)i) : 0;
            float wet=mix(lo,hi,curves[i][quality]);
            if (off) wet=mix(native.result.getSample((int)c,(int)i),wet,curves[i][oversamplingEnabled]);
            block.getChannelPointer(c)[i]=wet*envelope.getSample((int)c,(int)i);
        }
    cabinet.run(block,curves.data());
    for (size_t c=0;c<nc;++c)
        for (size_t i=0;i<n;++i)
        {
            auto& x=audio.getChannelPointer(c)[i];
            const auto& v=curves[i];
            const float wet=block.getChannelPointer(c)[i]*v[output];
            x=v[bypass]>=1 ? x : mix(wet,x,v[bypass]);
            outMax=std::max(outMax,std::abs(x));
        }
    inputPeak=std::max(inputPeak.load(),inMax);
    outputPeak=std::max(outputPeak.load(),outMax);
    gateLevel=gateMax;
}

static bool decode(const MemoryBlock& wav,Impulse& ir)
{
    if (!wav.getSize() || wav.getSize()>2*1024*1024) return false;
    std::unique_ptr<AudioFormatReader> reader(WavAudioFormat().createReaderFor(new MemoryInputStream(wav,false),true));
    if (!reader || reader->numChannels<1 || reader->numChannels>2 || reader->sampleRate<8000 ||
        reader->sampleRate>192000 || reader->lengthInSamples<2 || reader->lengthInSamples>reader->sampleRate*.5)
        return false;
    ir.samples.setSize((int)reader->numChannels,(int)reader->lengthInSamples);
    if (!reader->read(&ir.samples,0,ir.samples.getNumSamples(),0,true,true)) return false;
    for (int c=0;c<ir.samples.getNumChannels();++c)
        for (int i=0;i<ir.samples.getNumSamples();++i)
            if (!std::isfinite(ir.samples.getSample(c,i))) return false;
    if (ir.samples.getMagnitude(0,ir.samples.getNumSamples())<1.e-6f) return false;
    ir.rate=reader->sampleRate;
    return true;
}

bool Processor::loadIR(const File& file)
{
    MemoryBlock wav;
    Impulse ir;
    if (file.getSize()>2*1024*1024 || !file.loadFileAsData(wav) || !decode(wav,ir)) return false;
    {
        const ScopedLock guard(irLock);
        state.state.setProperty("ir",wav.toBase64Encoding(),nullptr);
        state.state.setProperty("irName",file.getFileName(),nullptr);
        cabinet.mailbox.publish(std::move(ir));
    }
    change(source,1);
    return true;
}

String Processor::irName() const
{
    const ScopedLock guard(irLock);
    return state.state["irName"].toString();
}

void Processor::getStateInformation(MemoryBlock& data)
{
    const ScopedLock guard(irLock);
    if (auto xml=state.copyState().createXml()) copyXmlToBinary(*xml,data);
}
void Processor::setStateInformation(const void* data,int size)
{
    auto xml=getXmlFromBinary(data,size);
    if (!xml || !xml->hasTagName("Tyrannotophia")) return;
    auto tree=ValueTree::fromXml(*xml);
    MemoryBlock wav;
    Impulse ir;
    auto encoded=tree["ir"].toString();
    if (!encoded.isEmpty() && (!wav.fromBase64Encoding(encoded) || !decode(wav,ir))) return;
    const ScopedLock guard(irLock);
    if (!tree.getChildWithProperty("id",defs[oversamplingEnabled].id).isValid())
        tree.appendChild(ValueTree("PARAM",{{"id",defs[oversamplingEnabled].id},{"value",1.f}}),nullptr);
    state.replaceState(tree);
    cabinet.mailbox.publish(std::move(ir));
}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new tyr::Processor; }
