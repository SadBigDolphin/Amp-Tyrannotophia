#include "../Source/Processor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <iostream>

using namespace juce;
using tyr::Processor;
static void check(bool valid, String message)
{
    if (!valid) throw std::runtime_error(message.toStdString());
}

static void manifest(Processor& p, File file)
{
    auto doc=JSON::parse(file);
    auto* list=doc["parameters"].getArray();
    check(doc["plugin"].toString()==p.getName() && doc["version"].toString()==JucePlugin_VersionString &&
          list && list->size()==p.getParameters().size(),"Manifest");
    StringArray seen;
    for(int i=0;i<list->size();++i)
    {
        const auto& row=list->getReference(i);
        auto* q=p.state.getParameter(row["id"].toString());
        check(q && p.getParameters()[i]==q && q->getName(64)==row["name"].toString() &&
              !seen.contains(q->getName(64)),"Order or name");
        seen.add(q->getName(64));
        auto near=[](float a,float b){ return std::abs(a-b)<.0002f; };
        check(near(q->convertFrom0to1(q->getDefaultValue()),(float)row["default"]),"Default "+seen[i]);
        auto range=q->getNormalisableRange();
        if (auto* texts=row["choices"].getArray())
        {
            check(q->getNumSteps()==texts->size(),"Choices");
            for(int j=0;j<texts->size();++j)
                check(q->getText(q->convertTo0to1((float)j),64)==(*texts)[j].toString(),"Choice "+seen[i]);
        }
        else if (row["type"].toString()=="bool") check(q->isBoolean(),"Toggle");
        else check(near(range.start,row["min"]) && near(range.end,row["max"]) &&
                   near(range.interval,row["step"]) && near(range.skew,row["skew"]) &&
                   q->getLabel()==row["unit"].toString(),"Range "+seen[i]);
        for(float value:{0.f,.5f,1.f})
        {
            const float snapped=range.snapToLegalValue(range.convertFrom0to1(value));
            check(near(q->convertFrom0to1(q->convertTo0to1(snapped)),snapped),"Mapping "+seen[i]);
        }
    }
    std::cout<<"Manifest OK: "<<seen.size()<<std::endl;
}
static void set(Processor& p,const char* id,float value)
{
    auto* q=p.state.getParameter(id);
    check(q!=nullptr,"Parameter");
    q->setValueNotifyingHost(q->convertTo0to1(value));
}
static void preview(Processor& p,File out)
{
    auto open=[&]{return std::unique_ptr<AudioProcessorEditor>(p.createEditor());};
    auto ui=open();
    auto* panel=ui->getChildComponent(0);
    auto snapshot=[&](String title)
    {
        FileOutputStream stream(out.getChildFile(title+".png"));
        stream.setPosition(0); stream.truncate();
        check(PNGImageFormat().writeImageToStream(ui->createComponentSnapshot(ui->getLocalBounds()),stream),"PNG");
    };
    snapshot("Tyrannotophia");
    auto* os=dynamic_cast<ComboBox*>(panel->findChildWithID("oversampling"));
    check(os && os->getText()=="Off", "Oversampling starts off");
    os->setSelectedItemIndex(2,sendNotificationSync);
    check(p.state.getParameter("quality")->getValue()==1 && p.state.getParameter("oversamplingEnabled")->getValue()==1,"8x");
    os->setSelectedItemIndex(0,sendNotificationSync);
    check(p.state.getParameter("quality")->getValue()==1 && p.state.getParameter("oversamplingEnabled")->getValue()==0,"Off retains ratio");
    for(String title:{"CABINET","POST EQ"})
    {
        bool found=false;
        for(auto* c:panel->getChildren())
            if(auto* b=dynamic_cast<TextButton*>(c); b && b->getName()==title)
            { b->onClick(); found=true; }
        check(found,"Page");
        snapshot(title);
    }
    int dials=0;
    for(auto* c:panel->getChildren())
        if(auto* s=dynamic_cast<Slider*>(c))
        {
            const auto* def=std::find_if(std::begin(tyr::defs),std::end(tyr::defs),
                [&](const auto& d){return s->getName()==d.name;});
            check(def!=std::end(tyr::defs),"Unknown knob");
            auto* q=p.state.getParameter(def->id);
            s->setValue(s->getMaximum(),sendNotificationSync);
            check(q && q->getValue()>.999f,"Binding "+s->getName());
            s->setValue(s->getDoubleClickReturnValue(),sendNotificationSync);
            check(std::abs(q->getValue()-q->getDefaultValue())<.001f,"Reset");
            ++dials;
        }
    check(dials==26,"Knobs "+String(dials));
    ui.reset();
    set(p,"mass",3.25f);
    ui=open();
    for(auto* c:ui->getChildComponent(0)->getChildren())
        if(auto* s=dynamic_cast<Slider*>(c); s && s->getName()=="Mass")
            check(std::abs(s->getValue()-3.25)<.001,"Reopen");
    p.applyPreset(0);
}
static constexpr int rate=48000;
static void writeWave(File f,const AudioBuffer<float>& b)
{
    auto file=f.createOutputStream();
    check(file && file->setPosition(0) && file->truncate().wasOk(),"File");
    std::unique_ptr<OutputStream> stream(std::move(file));
    auto writer=WavAudioFormat().createWriterFor(stream,AudioFormatWriterOptions()
                .withSampleRate(rate).withNumChannels(b.getNumChannels()).withBitsPerSample(24));
    check(writer && writer->writeFromAudioSampleBuffer(b,0,b.getNumSamples()),"WAV");
}

static void response(File out)
{
    Processor p;
    p.prepareToPlay(rate,128);
    MidiBuffer midi;
    AudioBuffer<float> b(1,5003);
    b.clear(); b.setSample(0,0,.31f);
    set(p,"bypass",1); p.reset();
    p.processBlock(b,midi);
    check(b.getSample(0,p.getLatencySamples())==.31f,"Dry latency");
    set(p,"bypass",0);
    for(auto id:{"amp","boost","eq","gate"}) set(p,id,0);
    AudioBuffer<float> ir(1,240);
    ir.clear(); ir.setSample(0,80,.65f); ir.setSample(0,130,.33f);
    const auto path=out.getChildFile("fixture.wav");
    writeWave(path,ir);
    check(p.loadIR(path) && !p.loadIR(out.getChildFile("Tyrannotophia.png")),"WAV validation");
    MemoryBlock state;
    p.getStateInformation(state);
    Processor restored;
    restored.setStateInformation(state.getData(),(int)state.getSize());
    check(restored.irName()=="fixture.wav","IR recall");
    restored.prepareToPlay(rate,128);
    b.clear(); b.setSample(0,0,.5f);
    restored.processBlock(b,midi);
    check(b.getMagnitude(0,0,120)<.001f && b.getMagnitude(0,140,12)>.05f,"IR audio");
    // Also test first import while prepared, after the background FFT rebuild.
    for(int i=0;i<40;++i)
    {
        b.clear();
        p.processBlock(b,midi);
        Thread::sleep(3);
    }
    b.clear(); b.setSample(0,0,.5f);
    p.processBlock(b,midi);
    check(b.getMagnitude(0,0,120)<.001f && b.getMagnitude(0,140,12)>.05f,"Live IR");
    Processor gate;
    gate.prepareToPlay(rate,61);
    for(int i=0;i<b.getNumSamples();++i) b.setSample(0,i,.0005f*std::sin(.04f*i));
    gate.processBlock(b,midi);
    check(b.getMagnitude(0,b.getNumSamples())<1.e-6f,"Gate leakage");
    std::cout<<"Recall, gate, IR and dry delay OK"<<std::endl;
}

static void automation()
{
    Processor a,b;
    MidiBuffer midi;
    for(auto* p:{&a,&b}) p->prepareToPlay(rate,128);
    AudioBuffer<float> whole(2,4096),pieces(2,4096);
    float error=0;
    for (int step=0;step<8;++step)
    {
        for(auto* p:{&a,&b})
        {
            set(*p,"quality",(float)(step%2));
            set(*p,"oversamplingEnabled",step%3 ? 1.f : 0.f);
            set(*p,"gain",9.f-step);
            set(*p,"grind",step+1.f);
            set(*p,"mass",2.f+step);
            set(*p,"cab",step==3 ? 0.f : 1.f);
        }
        for(int i=0;i<4096;++i)
        {
            const float x=.12f*std::sin((i+step*4096)*.012f);
            for(int c=0;c<2;++c) whole.setSample(c,i,c==0 ? x : 0);
        }
        pieces.makeCopyOf(whole);
        a.processBlock(whole,midi);
        for(int pos=0;pos<4096;pos+=73)
        {
            AudioBuffer<float> chunk(pieces.getArrayOfWritePointers(),2,pos,std::min(73,4096-pos));
            b.processBlock(chunk,midi);
        }
        for(int i=0;i<4096;++i)
        {
            const auto diff=std::abs(whole.getSample(0,i)-pieces.getSample(0,i));
            check(std::isfinite(diff),"Nonfinite automation");
            error=std::max(error,diff);
        }
    }
    std::cout<<"Block partition error "<<error<<std::endl;
    check(error<.0001f,"Automation block dependence");
}

// A short, original low-tuned test riff. Modal synthesis, no recorded DI.
static AudioBuffer<float> plucks()
{
    AudioBuffer<float> dry(2,rate*6);
    dry.clear();
    Random random(425);
    auto pluck=[&](int c,float beat,float fret,float length,bool mute,float amplitude)
    {
        const int start=roundToInt((.08f+beat*.75f+random.nextFloat()*.004f)*rate);
        const int n=roundToInt(length*rate);
        auto* x=dry.getWritePointer(c,start);
        const double freq=43.6535*std::pow(2.,(fret+c*.047)/12.);
        const double pick=.105+.04*random.nextDouble();
        for(int h=1;h<=124;++h)
        {
            const double omega=MathConstants<double>::twoPi*freq*h*std::sqrt(1.+h*h*.000013);
            if (omega>62000) break;
            double a=amplitude*std::sin(h*pick*3.14159)*std::sin(h*.235)/std::pow(h,1.2);
            const double decay=(mute ? 12. : 1.8)+h*.21+h*h*.0014;
            const double phase=random.nextDouble()*.35;
            for(int i=0;i<n;++i)
            {
                const double t=(double)i/rate;
                x[i]+=(float)(a*std::sin(phase+omega*(t+.0016*(1-std::exp(-36*t))))*
                              std::exp(-t*decay)*std::min(1.,(n-i)/300.));
            }
        }
        for(int i=0;i<850;++i)
            x[i]+=amplitude*.055f*(random.nextFloat()-.5f)*std::exp(-i/205.f);
    };
    for(int c=0;c<2;++c)
    {
        pluck(c,0,0,.35f,true,1);
        pluck(c,.75f,0,.15f,true,.85f);
        pluck(c,1,0,.24f,true,1);
        pluck(c,1.5f,1,.64f,false,.77f);
        pluck(c,1.51f,8,.63f,false,.52f);
        pluck(c,2.75f,0,.21f,true,.92f);
        pluck(c,3.25f,0,.17f,true,.72f);
        pluck(c,3.5f,0,.2f,true,.93f);
        pluck(c,4,0,.38f,true,1);
        pluck(c,5,3,.18f,true,.91f);
        pluck(c,5.25f,1,.18f,true,.86f);
        pluck(c,5.5f,0,.2f,true,.93f);
        pluck(c,6,0,1.16f,false,.76f);
        pluck(c,6.01f,7,1.15f,false,.55f);
    }
    dry.applyGain(.21f/dry.getMagnitude(0,dry.getNumSamples()));
    return dry;
}
static void audition(Processor& p,File out)
{
    auto dry=plucks();
    const int n=dry.getNumSamples();
    writeWave(out.getChildFile("Synthetic DI.wav"),dry);
    AudioBuffer<float> all(2,n*6);
    MidiBuffer midi;
    p.prepareToPlay(rate,257);
    for(int i=0;i<6;++i)
    {
        p.applyPreset(i); p.reset();
        AudioBuffer<float> b(dry);
        p.processBlock(b,midi);
        const float peak=b.getMagnitude(0,n);
        std::cout<<tyr::presets[i].name<<" peak "<<peak<<" RMS "<<b.getRMSLevel(0,0,n)<<std::endl;
        check(peak>.08f && peak<.999f && b.getMagnitude(0,n-3200,3200)<.002f,"Preset levels");
        for(int c=0;c<2;++c) all.copyFrom(c,n*i,b,c,0,n);
    }
    writeWave(out.getChildFile("Tyrannotophia.wav"),all);
}
int main(int argc,char** argv) try
{
    ScopedJuceInitialiser_GUI init;
    check(argc==2,"Pass plugin directory");
    auto root=File::getCurrentWorkingDirectory().getChildFile(argv[1]);
    auto out=File::getSpecialLocation(File::currentExecutableFile).getSiblingFile("checks");
    check(out.createDirectory().wasOk(),"Directory");
    Processor p;
    manifest(p,root.getChildFile("parameters.json"));
    preview(p,out);
    response(out);
    automation();
    audition(p,out);
    return 0;
}
catch (const std::exception& e) { std::cerr<<e.what()<<std::endl; return 1; }
