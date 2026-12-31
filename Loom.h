#pragma once
#include <algorithm>
#include <array>
#include "Rug.h"
#include <cmath>
#include <cstdint>

namespace loom {
constexpr int columns = 16, rows = 32;
#include "RugMix.inc"
static_assert(std::size(rugMix)==Rug::Styles*Rug::seeds*Rug::depths);
struct Pattern {
    std::array<unsigned, rows> bits{};
    int map=-1;
    float amount(int y,int x)const{
        return map>=0?rugMix[map][y*columns+x]/255.f:(warp(y,x)?1.f:0.f);
    }
    int type = -1, rule = -1;
    bool warp(int row, int x) const { return (bits[row % rows] >> x) & 1u; }
    void select(int design,int code,int seed=0,int depth=3) {
        if(design>=5){
            type=design;rule=code;
            map=Rug::index(std::clamp(design-5,0,int(Rug::Styles)-1),
                std::clamp(seed,0,Rug::seeds-1),std::clamp(depth,1,Rug::depths));
            return;
        }
        if (type == design && rule == code) return;
        type = design;
        rule = code;
        map=-1;
        unsigned ca = 1u << 7;
        for (int y = 0; y < rows; ++y) {
            unsigned next = 0;
            bits[y] = 0;
            for (int x = 0; x < columns; ++x) {
                const int d = std::abs(2*x - 15) + std::abs(2*(y%16) - 15);
                const int k = ((ca >> ((x+15)%16) & 1u) << 2)
                            | ((ca >> x & 1u) << 1) | (ca >> ((x+1)%16) & 1u);
                next |= ((unsigned(rule) >> k) & 1u) << x;
                bool a = false;
                switch(type) {
                    case 0: a = (x+y)%4 < 2; break; // twill
                    case 1: a = d%12 < 6; break;
                    case 2: a = std::sin(x*.65 + 1.8*std::sin(y*.3926990817)) > 0; break;
                    case 3: a = (ca >> x) & 1u; break;
                    default: a = (x==0 || x==15) ? (y%4<2)
                                : ((ca >> std::min(x,15-x)) & 1u) != 0; break;
                }
                if (a) bits[y] |= 1u << x;
            }
            ca = next;
        }
    }
};

struct Osc {
    double s=0, c=1, ds=0, dc=1;
    float gain=0;
    void tune(double hz, double rate, float level) {
        const double a = 6.28318530718*hz/rate;
        ds=std::sin(a); dc=std::cos(a);
        gain=hz < .46*rate ? level : 0.f;
    }
    float tick() {
        const auto t = s*dc + c*ds;
        c = c*dc - s*ds; s = t;
        return float(s)*gain;
    }
};

enum Source { Reed, Bell, Saw, Square, Strings, Breath, Organ, Brass, Grit, Wood,
              Vowel, Whisper, Hollow, Prism, Custom, SourceCount };
using Spectrum=std::array<float,columns>;
struct Patch {
    int type=Strings;
    Spectrum gains{1};
    bool operator==(const Patch& other)const{
        return type==other.type&&(type!=Custom||gains==other.gains);
    }
};
// One complete cycle, DC removed by the projection. Magnitudes are kept so
// partials remain phase coherent when the cloth exchanges two spectra.
inline bool analyse(const float* wave,int size,Spectrum& result){
    if(size<34||size>65536)return false;
    Spectrum s{};
    float sum=0;
    for(int h=1;h<=columns;h++){
        double a=0,b=0;
        for(int i=0;i<size;i++){
            if(!std::isfinite(wave[i]))return false;
            double phase=6.28318530718*h*i/size;
            a+=wave[i]*std::sin(phase);b+=wave[i]*std::cos(phase);
        }
        float v=float(2*std::hypot(a,b)/size);s[h-1]=v;sum+=v*v;
    }
    if(!std::isfinite(sum)||sum<1.e-9f)return false;
    for(auto& v:s)v=std::min(1.f,v/std::sqrt(sum));
    result=s;return true;
}

struct Bank {
    std::array<Osc,columns> partial{};
    std::array<float,columns> noise{};
    unsigned seed=1;
    float breath=0,attack=1,fade=1,wood=1,damping=1;
    int type=Reed;
    void start(const Patch& patch,double f,double rate,int side,int key){
        type=patch.type;
        seed=0x9e3779b9u*(1u+key+side*137);
        noise.fill(0);wood=1;
        damping=float(std::exp(-11./rate));
        attack=type==Strings||type==Brass?0.f:1.f;
        fade=float(1-std::exp(-(type==Strings?12.:30.)/rate));
        breath=float(1-std::exp(-6.28318530718*(type==Whisper?500:115)/rate));
        constexpr float horn[]={1,.83f,.68f,.54f,.38f,.29f,.22f,.13f,.08f};
        for(int x=0;x<columns;x++){
            int h=x+1;
            double hz=f*h,g=0;
            auto peak=[hz](double centre,double width){
                double d=(hz-centre)/width;return std::exp(-d*d);
            };
            switch(type){
                case Reed:g=(h%2?1.:.16)/h;break;
                case Bell:hz*=1.0006+.000075*x*x;g=(x==0?.72:1.)/std::sqrt(h);break;
                case Saw:g=1./h;break;
                case Square:g=h%2?1.12/h:0;break;
                case Strings:hz*=1+.0017*std::sin(h*4.12+side);
                    g=(.83+.57*peak(1700,740))/std::pow(h,.91);break;
                case Breath:g=1.48/std::sqrt(h);break;
                case Organ:g=h==1?.94:h==2?.59:h==3?.27:h==4?.43:h==6?.17:h==8?.12:0;break;
                case Brass:g=x<9?horn[x]*.76:0;hz*=1.00075;break;
                case Grit:g=h==1?1.07:(h%2?.94:.43)/std::pow(h,.74);break;
                case Wood:g=(h==1?1.:.22/h)+.51*peak(520,176)+.28*peak(1170,270);break;
                case Vowel:case Whisper:
                    g=(.21/h+.72*peak(710,160)+.62*peak(1100,185)+.37*peak(2510,270))*
                        (type==Whisper?2.45:1.);break;
                case Hollow:g=h==1?.91:h==4?.52:h==7?.42:h==10?.23:h==13?.12:0;break;
                case Prism:g=h==1?.76:.68*std::pow(.88,h)*(1+std::cos(h*2.35));break;
                case Custom:g=patch.gains[x];break;
            }
            partial[x]={};partial[x].tune(hz,rate,float(g));
        }
    }
    float tick(const std::array<float,columns>& mix,int side){
        float sum=0;
        for(int x=0;x<columns;x++){
            float v=partial[x].tick();
            if(type==Breath||type==Whisper){
                seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
                float r=float(seed>>8)*(2.f/16777216.f)-1;
                noise[x]+=breath*(r-noise[x]);
                v*=noise[x]*(type==Whisper?4.6f:5.7f)+(type==Breath?.17f:0.f);
            }
            if(type==Wood&&x>0)v*=.12f+.88f*wood;
            sum+=(side?1-mix[x]:mix[x])*v;
        }
        if(type==Wood)wood=wood>.0001f?wood*damping:0.f;
        if(type==Grit)sum=1.1f*std::tanh(1.7f*sum);
        attack+=fade*(1-attack);
        return sum*attack;
    }
};
// Crossfade only when a source changes under a held key. Coalesce successive
// automation events while the 12 ms transition is already running.
struct Lane {
    Bank current{},next{};
    Patch active{},pending{};
    int remaining=0,total=1;
    void start(const Patch& p,double f,double rate,int side,int key){
        remaining=0;total=int(.012*rate);active=p;current.start(p,f,rate,side,key);
    }
    float tick(const Spectrum& mix,int side,const Patch& p,double f,double rate,int key){
        if(!remaining&&!(p==active)){
            pending=p;next.start(pending,f,rate,side,key);remaining=total;
        }
        float v=current.tick(mix,side);
        if(remaining){
            float wet=next.tick(mix,side);
            v+=(wet-v)*(1-float(--remaining)/total);
            if(!remaining){current=next;active=pending;}
        }
        return v;
    }
};
struct Voice {
    int note=-1, channel=0;
    bool released=false;
    float velocity=0, env=0;
    double f=0;
    Lane lane[2];
    void start(int ch,int key,float vel,double rate,const Patch* p){
        note=key;channel=ch;velocity=vel;env=0;released=false;
        f=440*std::exp2((key-69)/12.);
        for(int i=0;i<2;i++)lane[i].start(p[i],f,rate,i,key);
    }
};
struct Stereo { float l=0,r=0; };

struct Engine {
    Pattern pattern;
    Patch patches[2]{{Strings},{Breath}};
    std::array<Voice,8> voices{};
    double rate=48000, pos=0;
    float slew=.002f, release=.0001f, depth=1, gain=.20f;
    std::array<float,columns> mix{};
    void prepare(double sr) {
        *this=Engine{};
        rate=sr;
        slew=float(1-std::exp(-1/(sr*.009)));
        pattern.select(1,90);
    }
    void setRelease(float seconds) { release=float(std::exp(-6.91/(seconds*rate))); }
    void on(int ch,int key,float vel) {
        auto* v=&voices[0];
        for(auto& q:voices) {
            if(q.note==key && q.channel==ch) {v=&q;break;}
            if(q.note<0 || (v->note>=0 && q.env<v->env)) v=&q;
        }
        v->start(ch,key,vel,rate,patches);
    }
    void off(int ch,int key) {
        for(auto& v:voices) if(v.channel==ch && (key<0 || v.note==key)) v.released=true;
    }
    Stereo tick(float speed,float targetDepth,float volume) {
        depth+=slew*(targetDepth-depth); gain+=slew*(volume-gain);
        const int row=int(pos);
        pos+=speed/rate;
        if(pos>=rows) pos-=rows;
        for(int x=0;x<columns;++x) {
            float target=.5f + depth*(pattern.amount(row,x)-.5f);
            mix[x]+=slew*(target-mix[x]);
        }
        Stereo out;
        for(auto& v:voices) if(v.note>=0) {
            if(v.released) v.env*=release;
            else v.env+=slew*(v.velocity-v.env);
            if(v.released && v.env<.00005f) {v.note=-1;continue;}
            float a=v.lane[0].tick(mix,0,patches[0],v.f,rate,v.note);
            float b=v.lane[1].tick(mix,1,patches[1],v.f,rate,v.note);
            out.l+=(a+.72f*b)*v.env;
            out.r+=(b+.72f*a)*v.env;
        }
        return {.93f*std::tanh(out.l*gain),.93f*std::tanh(out.r*gain)};
    }
};
}
