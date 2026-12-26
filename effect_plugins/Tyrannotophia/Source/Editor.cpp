#include "Processor.h"
#include "Hardware.h"

namespace tyr
{
namespace
{
using namespace art;
using State=AudioProcessorValueTreeState;

class Panel final : public Component,private Timer
{
    Processor& proc;
    Metal style;
    Image background=chassis();
    Slider knobs[Param::count];
    ComboBox menus[Param::count],factory;
    TextButton switches[Param::count],tabs[3],prev{"<"},next{">"},load{"LOAD WAV"};
    std::unique_ptr<State::SliderAttachment> dials[Param::count];
    std::unique_ptr<State::ComboBoxAttachment> choices[Param::count];
    std::unique_ptr<State::ButtonAttachment> toggles[Param::count];
    std::unique_ptr<ParameterAttachment> osFactor, osEnabled;
    std::unique_ptr<FileChooser> chooser;
    int page=0;
    float inMeter=0,outMeter=0;
    bool invalid=false;

    void dial(Param key,int cx,int cy,int size)
    {
        auto& s=knobs[key];
        addAndMakeVisible(s);
        s.setName(defs[key].name);
        s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(Slider::NoTextBox,false,0,0);
        s.setRotaryParameters(3.93f,8.636f,true);
        s.setMouseDragSensitivity(200);
        s.setBounds(cx-size/2,cy-size/2,size,size);
        dials[key]=std::make_unique<State::SliderAttachment>(proc.state,defs[key].id,s);
    }
    void menu(Param key,int x,int y,int w)
    {
        auto& m=menus[key];
        addAndMakeVisible(m);
        m.setName(defs[key].name);
        m.setBounds(x,y,w,32);
        m.addItemList(StringArray::fromTokens(defs[key].options,"|",""),1);
        choices[key]=std::make_unique<State::ComboBoxAttachment>(proc.state,defs[key].id,m);
    }
    void button(TextButton& b,String name,int x,int y,int w)
    {
        addAndMakeVisible(b);
        b.setButtonText(name);
        b.setBounds(x,y,w,32);
        b.setMouseCursor(MouseCursor::PointingHandCursor);
    }
    void toggle(Param key,String title,int x,int y,int w)
    {
        auto& b=switches[key];
        button(b,title,x,y,w);
        b.setName(defs[key].name);
        b.setClickingTogglesState(true);
        toggles[key]=std::make_unique<State::ButtonAttachment>(proc.state,defs[key].id,b);
    }
    void select(int index)
    {
        page=index;
        for(int i=0;i<3;++i) tabs[i].setToggleState(page==i,dontSendNotification);
        for(int i=0;i<Param::count;++i)
        {
            if (i==amp || i==cab || i==eq || i==gate || i==boost || i==bypass || i==quality) continue;
            bool show=i<=sag || (page==0 && i>=threshold && i<=level)
                    || (page==1 && i>=source && i<=distB) || (page==2 && (i==lowCut || i==highCut));
            if (dials[i]) knobs[i].setVisible(show);
            if (choices[i]) menus[i].setVisible(show);
        }
        load.setVisible(page==1);
        repaint();
    }
    void timerCallback() override
    {
        inMeter=std::max(inMeter*.84f,proc.inputPeak.exchange(0));
        outMeter=std::max(outMeter*.84f,proc.outputPeak.exchange(0));
        factory.setSelectedId(proc.presetIndex()+1,dontSendNotification);
        repaint();
    }
    void meter(Graphics& g,int x,float v)
    {
        const float db=Decibels::gainToDecibels(v);
        for (int i=0;i<20;++i)
        {
            g.setColour(db>=-38+2*i ? (i<16 ? ivory : red) : Colour(0xff424246));
            g.fillRect(x+6*i,29,4,9);
        }
    }
    void caption(Graphics& g,Param key,String title,int y)
    {
        auto& s=knobs[key];
        const bool hover=s.isMouseOverOrDragging();
        auto value=String(s.getValue(),defs[key].step<.1f ? 2 : defs[key].step<1 ? 1 : 0);
        label(g,hover ? value+" "+defs[key].unit : title,s.getBounds().getCentreX(),y,
                108,key>=gain && key<=sag ? 17.f : 14.f,hover ? red : ivory);
    }
public:
    explicit Panel(Processor& p):proc(p)
    {
        setLookAndFeel(&style);
        setSize(width,height);
        dial(input,44,32,54); dial(output,1076,32,54);
        addAndMakeVisible(factory);
        factory.setBounds(432,16,256,34);
        factory.setJustificationType(Justification::centred);
        for(int i=0;i<(int)std::size(presets);++i) factory.addItem(presets[i].name,i+1);
        factory.setSelectedId(proc.presetIndex()+1,dontSendNotification);
        factory.onChange=[this]{ proc.applyPreset(factory.getSelectedItemIndex()); };
        button(prev,"<",391,17,34); button(next,">",695,17,34);
        prev.onClick=[this]{ proc.applyPreset((proc.presetIndex()+5)%6); timerCallback(); };
        next.onClick=[this]{ proc.applyPreset((proc.presetIndex()+1)%6); timerCallback(); };
        auto& os=menus[quality];
        addAndMakeVisible(os);
        os.setName(defs[quality].name);
        os.setComponentID("oversampling");
        os.setBounds(273,17,79,32);
        os.addItemList({"Off","4x","8x"},1);
        auto* factor=proc.state.getParameter(defs[quality].id);
        auto* enabled=proc.state.getParameter(defs[oversamplingEnabled].id);
        auto sync=[this,factor,enabled](float) {
            menus[quality].setSelectedItemIndex(enabled->getValue()>.5f ? 1+roundToInt(factor->getValue()) : 0,
                                                dontSendNotification);
        };
        osFactor=std::make_unique<ParameterAttachment>(*factor,sync);
        osEnabled=std::make_unique<ParameterAttachment>(*enabled,sync);
        osEnabled->sendInitialUpdate();
        os.onChange=[this] {
            const int i=menus[quality].getSelectedItemIndex();
            if (i>0) osFactor->setValueAsCompleteGesture(float(i-1));
            osEnabled->setValueAsCompleteGesture(i>0 ? 1.f : 0.f);
        };
        toggle(bypass,"POWER",768,17,88);
        int cx=80;
        for(auto i:{gain,bass,mid,treble,mass,grind,sag,presence,master})
        {
            dial(i,cx,346,110); cx+=120;
        }
        toggle(gate,"GATE",34,452,78); toggle(boost,"BOOST",120,452,81);
        toggle(amp,"AMP",209,452,74); toggle(cab,"CAB",291,452,74);
        toggle(eq,"EQ",373,452,68);
        const char* titles[]={"GATE + BOOST","CABINET","POST EQ"};
        for(int i=0;i<3;++i)
        {
            button(tabs[i],titles[i],564+176*i,452,170);
            tabs[i].setName(titles[i]);
            tabs[i].onClick=[this,i]{ select(i); };
        }
        menu(mode,53,568,113);
        cx=234;
        for(auto i:{threshold,attack,hold,release})
        {
            dial(i,cx,569,82); cx+=105;
        }
        cx=734;
        for(auto i:{drive,tight,level})
        {
            dial(i,cx,569,82); cx+=140;
        }
        menu(source,50,520,151);
        button(load,"LOAD WAV",50,562,151);
        load.onClick=[this]
        {
            chooser=std::make_unique<FileChooser>("Load cabinet impulse",File{},"*.wav");
            chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                [safe=SafePointer<Panel>(this)](const FileChooser& fc)
                {
                    if (safe && fc.getResult().existsAsFile()) safe->invalid=!safe->proc.loadIR(fc.getResult());
                });
        };
        dial(speaker,300,569,82); dial(blend,417,569,82);
        menu(micA,516,550,100); menu(micB,799,550,100);
        dial(posA,665,569,72); dial(distA,750,569,72);
        dial(posB,946,569,72); dial(distB,1033,569,72);
        dial(lowCut,388,569,90); dial(highCut,730,569,90);
        select(0);
        startTimerHz(25);
    }
    ~Panel() override { stopTimer(); setLookAndFeel(nullptr); }

    void paint(Graphics& g) override
    {
        g.drawImageAt(background,0,0);
        meter(g,118,inMeter); meter(g,884,outMeter);
        for (auto key:{input,output})
        {
            const int cx=key==input ? 176 : 943;
            label(g,key==input ? "INPUT" : "OUTPUT",cx,17,120,13,silver);
            label(g,String(knobs[key].getValue(),1)+" dB",cx,51,120,13,ivory);
        }
        const bool live=!switches[bypass].getToggleState();
        if(live)
        {
            for(float x:{110,221,899,1010})
                glow(g,x,169,78,Colour(0xffff3600).withAlpha(.055f+.27f*std::min(1.f,outMeter*1.8f)));
        }
        else
        {
            g.setColour(Colour(0xaa030303)); g.fillRect(54,70,1012,195);
        }
        for(auto i:{gain,bass,mid,treble,mass,grind,sag,presence,master})
            caption(g,i,String(defs[i].name).toUpperCase(),415);
        g.setColour(Colour(0xff404044)); g.drawVerticalLine(500,453,483);
        if (page==0)
        {
            g.drawVerticalLine(638,520,635);
            label(g,"GATE MODE",109,541,126,14,silver);
            if (switches[gate].getToggleState())
            {
                const float v=proc.gateLevel.load();
                glow(g,109,620,16,red.withAlpha(.75f*v));
                g.setColour(Colour(0xff4d2924).interpolatedWith(red,v)); g.fillEllipse(105,616,8,8);
            }
            for(auto i:{threshold,attack,hold,release,drive,tight,level})
                caption(g,i,String(defs[i].name).fromLastOccurrenceOf(" ",false,false).toUpperCase(),628);
        }
        if (page==1)
        {
            g.drawVerticalLine(225,520,635); g.drawVerticalLine(490,520,635);
            String file=proc.irName();
            const bool external=menus[source].getSelectedItemIndex()==1;
            const auto status=external ? (file.isEmpty() ? String("NO IR  /  INTERNAL") : file)
                                       : String("INTERNAL  4 x 12");
            label(g,invalid ? "INVALID WAV" : status,125,624,175,14,invalid ? red : silver);
            caption(g,speaker,"V30 / K100",628); caption(g,blend,"A / B",628);
            label(g,"MIC A",566,530,100,14,silver); label(g,"MIC B",849,530,100,14,silver);
            for(auto i:{posA,posB}) caption(g,i,"EDGE",628);
            for(auto i:{distA,distB}) caption(g,i,"DIST",628);
        }
        if(page==2)
        {
            label(g,"LOW CUT",233,565,150,17,silver);
            label(g,"HIGH CUT",887,565,150,17,silver);
            for(auto key:{lowCut,highCut})
                caption(g,key,String((int)knobs[key].getValue())+" Hz",630);
            Path response;
            const double sr=proc.getSampleRate()>0 ? proc.getSampleRate() : 48000.;
            auto warp=[sr](double hz){return std::tan(MathConstants<double>::pi*std::min(.49,hz/sr));};
            const double lo=warp(knobs[lowCut].getValue()),hi=warp(knobs[highCut].getValue());
            g.setColour(Colour(0xff39393b));
            for (int x=460;x<=660;x+=40) g.drawVerticalLine(x,532,610);
            for (int y=540;y<=600;y+=20) g.drawHorizontalLine(y,460,660);
            for(int i=0;i<=200;++i)
            {
                const double f=warp(10*std::pow(2000.,i/200.));
                const double db=10*std::log10((1+lo*lo/(f*f))*(1+f*f/(hi*hi)));
                const float y=540+(float)std::min(70.,db*2.5);
                if(i==0) response.startNewSubPath(460,y);
                else response.lineTo(460.f+i,y);
            }
            g.setColour(switches[eq].getToggleState() ? red : silver); g.strokePath(response,PathStrokeType(2.f));
        }
    }
};
class Editor final : public AudioProcessorEditor
{
    Panel panel;
public:
    explicit Editor(Processor& p) : AudioProcessorEditor(p),panel(p)
    {
        addAndMakeVisible(panel);
        setResizable(true,true);
        getConstrainer()->setFixedAspectRatio((double)width/height);
        setResizeLimits(784,462,1680,990);
        setSize(width,height);
    }
    void resized() override
    {
        panel.setTransform(AffineTransform::scale((float)getWidth()/width,(float)getHeight()/height));
    }
};
}
juce::AudioProcessorEditor* Processor::createEditor() { return new Editor(*this); }
}
