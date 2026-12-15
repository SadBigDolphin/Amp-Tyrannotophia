#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace tyr::art
{
using namespace juce;
constexpr int width=1120,height=660;
const Colour ivory(0xffe5ddd0), red(0xfff05038), silver(0xffa9a6a2), black(0xff09090b);
inline Font font(float size,float tracking=.065f)
{
    return Font(FontOptions("Bahnschrift",size,Font::bold).withKerningFactor(tracking));
}
inline void label(Graphics& g,String text,int cx,int y,int w,float size,Colour ink)
{
    g.setColour(ink); g.setFont(font(size));
    g.drawText(text,cx-w/2,y-12,w,24,Justification::centred);
}
inline void gradient(Graphics& g,uint32 a,uint32 b,float y1,float y2)
{
    g.setGradientFill(ColourGradient(Colour(a),0,y1,Colour(b),0,y2,false));
}
inline void glow(Graphics& g,float x,float y,float radius,Colour colour)
{
    g.setGradientFill(ColourGradient(colour,x,y,colour.withAlpha(0.f),x+radius,y,true));
    g.fillEllipse(x-radius,y-radius,2*radius,2*radius);
}
inline void screw(Graphics& g,float x,float y)
{
    Graphics::ScopedSaveState saved(g);
    g.addTransform(AffineTransform::rotation(x+y).translated(x,y));
    g.setColour(Colours::black); g.fillEllipse(-8,-8,16,16);
    gradient(g,0xff57585a,0xff18191b,-6,6); g.fillEllipse(-6,-6,12,12);
    g.setColour(black); g.fillRect(-5.f,-1.f,10.f,2.f);
    g.fillRect(-1.f,-5.f,2.f,10.f);
}
inline void tube(Graphics& g,float x)
{
    Graphics::ScopedSaveState save(g);
    g.addTransform(AffineTransform::translation(x,168));
    glow(g,0,7,105,Colour(0x89af2105));
    for (int i=-2;i<=2;++i)
    {
        g.setColour(Colour(0xff753a28));
        g.fillRect(i*9-1,44,2,32);
    }
    ColourGradient glass(Colour(0xff100d0e),-36,0,Colour(0xff231719),36,0,false);
    glass.addColour(.09,Colour(0xff704037)); glass.addColour(.2,Colour(0xff291312));
    glass.addColour(.66,Colour(0xff6c2013)); glass.addColour(.91,Colour(0xff432320));
    g.setGradientFill(glass); g.fillRoundedRectangle(-36,-72,72,140,20);
    g.setColour(Colour(0xbfa07c65)); g.drawRoundedRectangle(-36,-72,72,140,20,1.2f);
    for (float h:{-58.f,48.f})
    {
        glow(g,0,h,43,Colour(0xbafe3704));
        g.setColour(Colour(0xfff6510d)); g.fillRoundedRectangle(-22,h,44,5,2);
        g.setColour(Colour(0xffffbc58)); g.fillRect(-15.f,h+1,30.f,2.f);
    }
    for (int side:{-1,1})
    {
        const auto dx=side*17;
        gradient(g,0xff773528,0xff1e0e0e,-49,42);
        g.fillRect(dx-11,-48,22,90);
        g.setColour(Colour(0xffe6582e)); g.drawVerticalLine(dx+side*10,-46,42);
        for(int y=-40;y<40;y+=9)
        {
            g.setColour(Colour(0xff210c09)); g.fillRect(dx-6,y,12,4);
            g.setColour(Colour(0xffff5319)); g.fillRect(dx-6,y,12,1);
        }
        g.setColour(Colour(0x55ffdec9)); g.fillRoundedRectangle(dx*1.84f-1,-47,2,76,1);
    }
    glow(g,0,0,57,Colour(0xaaff2d00));
    g.setColour(Colour(0xffff5b16)); g.fillRect(-4,-51,8,98);
    g.setColour(Colour(0xffffd175)); g.fillRect(-1,-51,2,98);
    for (int y=-47;y<47;y+=6)
    {
        g.setColour(Colour(0xff651c0d)); g.drawLine(-9,(float)y,9,(float)y+3,1.3f);
    }
    gradient(g,0xff351614,0xff080809,58,77);
    g.fillRoundedRectangle(-40,58,80,22,3);
    g.setColour(Colour(0xff764638)); g.drawHorizontalLine(58,-38,38);
}
inline void insignia(Graphics& g)
{
    // Engraved wordmark and paired blades.
    GlyphArrangement glyphs;
    glyphs.addLineOfText(Font(FontOptions("Impact",80,Font::plain).withKerningFactor(.028f)),
                         "TYRANNOTOPHIA",0,0);
    Path mark;
    glyphs.createPath(mark);
    mark.scaleToFit(310,138,500,59,false);
    for(int sign:{-1,1})
    {
        Path blade;
        blade.startNewSubPath(560,98);
        blade.lineTo(569,119); blade.lineTo(715,112); blade.lineTo(578,125);
        blade.lineTo(841,115); blade.lineTo(802,132); blade.lineTo(811,125);
        blade.lineTo(568,133); blade.lineTo(560,124);
        blade.closeSubPath();
        blade.startNewSubPath(560,243); blade.lineTo(573,211);
        blade.lineTo(800,207); blade.lineTo(820,195); blade.lineTo(805,216);
        blade.lineTo(597,215); blade.lineTo(655,223); blade.lineTo(570,219);
        blade.closeSubPath();
        blade.addTriangle(823,135,843,126,821,190);
        blade.addTriangle(833,172,848,128,855,133);
        if (sign<0) blade.applyTransform(AffineTransform(-1,0,1120,0,1,0));
        mark.addPath(blade);
    }
    g.setColour(Colours::black);
    g.strokePath(mark,PathStrokeType(7),AffineTransform::translation(0,3));
    ColourGradient chrome(Colour(0xff807e79),0,117,Colour(0xffa5a098),0,219,false);
    chrome.addColour(.22,Colour(0xffeeeade)); chrome.addColour(.5,Colour(0xffcac4b7));
    chrome.addColour(.53,Colour(0xffaaa69f)); chrome.addColour(.75,Colour(0xffe7e0d4));
    g.setGradientFill(chrome); g.fillPath(mark);
    g.setColour(Colour(0xffefe8d9)); g.strokePath(mark,PathStrokeType(.65f));
    g.reduceClipRegion(mark);
    Random r(954);
    for(int i=0;i<1800;++i)
    {
        float x=(float)r.nextInt(590)+266, y=(float)r.nextInt(108)+117;
        g.setColour(black.withAlpha(.48f*r.nextFloat()));
        g.drawLine(x,y,x+r.nextFloat()*3,y-r.nextFloat()*4,.65f);
    }
}
inline Image chassis()
{
    Image image(Image::RGB,width,height,true);
    Graphics g(image);
    g.fillAll(black);
    gradient(g,0xff26272a,0xff141517,0,68); g.fillRect(0,0,width,67);
    gradient(g,0xff080708,0xff26100e,70,230); g.fillRect(0,70,width,195);
    for(float x:{110,221,899,1010}) tube(g,x);
    Path mesh;
    for(int row=0;row<32;++row)
        for(int col=0;col<127;++col)
            mesh.addPolygon({col*9.f+(row%2)*4.5f,68+row*7.8f},6,5.16f);
    g.setColour(Colour(0x88666362));
    g.strokePath(mesh,PathStrokeType(1.6f),AffineTransform::translation(0,.9f));
    g.setColour(Colour(0xee09090b)); g.strokePath(mesh,PathStrokeType(1.7f));
    {
        Graphics::ScopedSaveState save(g);
        insignia(g);
    }
    for(int x:{0,1066})
    {
        gradient(g,0xff363638,0xff141416,66,257);
        g.fillRect(x,67,54,199);
        g.setColour(black); g.fillRoundedRectangle((float)x+15,93,24,146,10);
        gradient(g,0xff6d6d6e,0xff29292b,106,136);
        g.fillRoundedRectangle((float)x+19,100,16,132,7);
        screw(g,x+27.f,80); screw(g,x+27.f,252);
    }
    gradient(g,0xff393a3c,0xff141517,270,441); g.fillRect(0,266,width,177);
    gradient(g,0xff202125,0xff0e0f11,494,660); g.fillRect(0,494,width,166);
    for(int y:{65,266,440,492})
    {
        g.setColour(Colours::black); g.fillRect(0,y,width,4);
        g.setColour(Colour(0xff4b4b4d)); g.fillRect(0,y+4,width,1);
    }
    Random r(120);
    for(int i=0;i<94000;++i)
    {
        g.setColour(Colours::white.withAlpha(.035f*r.nextFloat()));
        g.fillRect(r.nextInt(width),r.nextInt(height),1+r.nextInt(3),1);
    }
    for(float x:{16,1104}) for(float y:{285,421,516,642}) screw(g,x,y);
    return image;
}

struct Metal : LookAndFeel_V4
{
    Metal()
    {
        setColour(ComboBox::textColourId,ivory);
        setColour(PopupMenu::backgroundColourId,Colour(0xff1a1a1d));
        setColour(PopupMenu::highlightedBackgroundColourId,Colour(0xff982a1c));
    }
    Font getComboBoxFont(ComboBox& c) override { return font(c.getWidth()>180 ? 18.f : 15.f); }
    void drawComboBox(Graphics& g,int w,int h,bool,int,int,int,int,ComboBox& c) override
    {
        auto b=c.getLocalBounds().toFloat().reduced(.6f);
        g.setColour(black); g.fillRoundedRectangle(b,4);
        g.setColour(c.isMouseOver(true)?red:Colour(0xff515156)); g.drawRoundedRectangle(b,4,1);
        Path p; p.addTriangle(w-18.f,h*.5f-2,w-9.f,h*.5f-2,w-13.5f,h*.5f+3);
        g.setColour(silver); g.fillPath(p);
    }
    void drawButtonBackground(Graphics& g,Button& b,const Colour&,bool hover,bool down) override
    {
        auto r=b.getLocalBounds().toFloat().reduced(.7f);
        const bool active=b.getToggleState()!=(b.getName()=="Bypass");
        gradient(g,down ? 0xff0a0a0b : 0xff2d2e31,0xff16171a,0,r.getHeight());
        g.fillRoundedRectangle(r,4);
        g.setColour(hover ? ivory : Colour(0xff47474a)); g.drawRoundedRectangle(r,4,1);
        if (active)
        {
            g.setColour(red); g.fillRoundedRectangle(r.removeFromBottom(3).reduced(4,0),1);
        }
    }
    void drawButtonText(Graphics& g,TextButton& b,bool hover,bool) override
    {
        g.setColour(hover || (b.getToggleState()!=(b.getName()=="Bypass")) ? ivory : silver);
        g.setFont(font(15)); g.drawText(b.getButtonText(),b.getLocalBounds(),Justification::centred);
    }
    void drawRotarySlider(Graphics& g,int x,int y,int w,int h,float v,float start,float end,Slider& s) override
    {
        Graphics::ScopedSaveState saved(g);
        const float scale=std::min(w,h)/100.f;
        g.addTransform(AffineTransform::scale(scale).translated(x+w*.5f,y+h*.5f));
        const float angle=start+(end-start)*v;
        const bool active=s.isMouseOverOrDragging();
        for (int i=0;i<=30;++i)
        {
            const float a=start+(end-start)*i/30.f;
            const float dx=std::sin(a), dy=-std::cos(a);
            const float inner=i%3==0 ? 43.f : 46.f;
            g.setColour(i%3==0 ? ivory : Colour(0xff79797a));
            g.drawLine(dx*inner,dy*inner,dx*49,dy*49,i%3==0 ? 1.6f : 1);
        }
        Path arc; arc.addCentredArc(0,0,40,40,0,start,angle,true);
        g.setColour(active ? Colour(0xffff9069) : red); g.strokePath(arc,PathStrokeType(2.3f));
        g.setColour(Colour(0xaa000000)); g.fillEllipse(-38,-33,76,78);
        gradient(g,0xff09090a,0xff050505,-36,37); g.fillEllipse(-37,-37,74,74);
        for (int i=0;i<64;++i)
        {
            const float a=i*6.283185f/64, dx=std::sin(a),dy=-std::cos(a);
            g.setColour(Colour(0xff414143).withMultipliedBrightness(1-.5f*dy));
            g.drawLine(dx*30,dy*30,dx*35,dy*35,1.65f);
        }
        gradient(g,0xff939293,0xff282829,-30,30); g.fillEllipse(-31,-31,62,62);
        gradient(g,0xff424347,0xff111214,-30,30); g.fillEllipse(-29.5f,-29.5f,59,59);
        g.setColour(Colour(0x30000000));
        for(float r=12;r<29;r+=1.6f) g.drawEllipse(-r,-r,2*r,2*r,.6f);
        g.addTransform(AffineTransform::rotation(angle));
        g.setColour(black); g.fillRoundedRectangle(-3.3f,-33,6.6f,19,2);
        g.setColour(ivory); g.fillRoundedRectangle(-2,-33,4,18,1);
        g.setColour(red); g.fillRoundedRectangle(-2,-36,4,5,1);
    }
};
}
