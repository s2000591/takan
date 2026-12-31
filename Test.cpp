#include "Loom.h"
#include <cstdlib>
#include <iostream>
#define check(valid) do { if(!(valid)){std::cerr<<"Test failed at line "<<__LINE__<<"\n";std::abort();} } while(0)
int main() {
    loom::Engine e;
    for(double rate:{44100.,48000.,96000.}) {
        for(int design=0;design<5+loom::Rug::Styles;++design) {
            e.prepare(rate);
            e.pattern.select(design,90);
            if(design==3) check(e.pattern.bits[1]==320);
            if(design==4) for(int i=0;i<32;++i) for(int j=0;j<8;++j)
                check(e.pattern.warp(i,j)==e.pattern.warp(i,15-j));
            check(e.tick(16,1,.2f).l==0);
            e.setRelease(.05f);
            for (int n=0;n<12;++n) e.on(1,30+8*n,.8f);
            float peak=0;
            for(int i=0;i<rate;++i) {
                auto p=e.tick(16,1,.2f);
                check(std::abs(p.l)<=.93f && std::abs(p.r)<=.93f);
                peak=std::max(peak,std::abs(p.l));
            }
            check(peak>.02f && std::abs(e.pos-16)<.001);
            e.off(1,-1);
            for(int i=0;i<rate/8;++i) e.tick(1,1,.2f);
            check(e.tick(1,1,.2f).r==0);
        }
    }
    for(int style=0;style<loom::Rug::Styles;style++){
        for(int variant=0;variant<3;variant++){
            loom::Rug r(style,variant,variant+1,variant);
            auto mix=r.audio();
            loom::Pattern pattern;
            pattern.select(style+5,90,variant,variant+1);
            for(int i=0;i<512;i++){
                float b=pattern.amount(i/16,i%16);
                check(b>=0&&b<=1&&std::abs(b-mix[i]/255.f)<.01f);
            }
            for(int y=0;y<r.height/2;y++)for(int x=0;x<r.width/2;x++){
                auto c=r.pixels[y*r.width+x];
                check(c<r.Count);
                check(c==r.pixels[y*r.width+r.width-1-x]);
                check(c==r.pixels[(r.height-1-y)*r.width+x]);
            }
            pattern.select(3,90);check(pattern.map<0);
        }
    }
    loom::Spectrum spectrum{};
    float wav[256]{};
    check(!loom::analyse(wav,256,spectrum));
    for(int i=0;i<256;i++)wav[i]=float(std::sin(i*6.28318530718*5/256));
    check(loom::analyse(wav,256,spectrum)&&spectrum[4]>.9999f&&spectrum[0]<.0001f);
    e.prepare(48000);
    e.pattern.select(5,30);
    e.on(1,48,.8f);
    for(int a=0;a<loom::SourceCount;a++)for(int b=0;b<loom::SourceCount;b++){
        e.patches[0]={a,spectrum};e.patches[1]={b,spectrum};
        double energy=0;
        for(int i=0;i<2400;i++){
            auto v=e.tick(4,.75f,.2f);
            check(std::isfinite(v.l)&&std::isfinite(v.r)&&std::abs(v.l)<=.93f&&std::abs(v.r)<=.93f);
            if(i>600)energy+=v.l*v.l+v.r*v.r;
        }
        check(energy>.0001&&e.voices.back().lane[0].active.type==a&&e.voices.back().lane[1].active.type==b);
    }
    std::cout<<"Loom OK\n";
}
