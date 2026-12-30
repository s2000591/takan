#include "Loom.h"
#include <cstdlib>
#include <iostream>
void check(bool valid) {if(!valid) std::abort();}
int main() {
    loom::Engine e;
    for(double rate:{44100.,48000.,96000.}) {
        for(int design=0;design<5;++design) {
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
    std::cout<<"Loom OK\n";
}
