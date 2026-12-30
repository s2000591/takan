#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace loom {
constexpr int columns = 16, rows = 32;
struct Pattern {
    std::array<unsigned, rows> bits{};
    int type = -1, rule = -1;
    bool warp(int row, int x) const { return (bits[row % rows] >> x) & 1u; }
    void select(int design, int code) {
        if (type == design && rule == code) return;
        type = design;
        rule = code;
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

struct Voice {
    int note=-1, channel=0;
    bool released=false;
    float velocity=0, env=0;
    std::array<Osc,columns> a{}, b{};
    void start(int ch, int key, float vel, double rate) {
        note=key; channel=ch; velocity=vel; env=0; released=false;
        const double f=440*std::exp2((key-69)/12.);
        for (int x=0;x<columns;++x) {
            const int h=x+1;
            // Reed-like odd partials and a stretched, slightly beating bell bank.
            a[x].tune(f*h,rate,(h%2 ? 1.f : .16f)/h);
            b[x].tune(f*h*(1.0006+.000075*x*x),rate,(x==0?.72f:1.f)/std::sqrt(float(h)));
        }
    }
};
struct Stereo { float l=0,r=0; };

struct Engine {
    Pattern pattern;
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
        v->start(ch,key,vel,rate);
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
            float target=.5f + depth*(pattern.warp(row,x)?.5f:-.5f);
            mix[x]+=slew*(target-mix[x]);
        }
        Stereo out;
        for(auto& v:voices) if(v.note>=0) {
            if(v.released) v.env*=release;
            else v.env+=slew*(v.velocity-v.env);
            if(v.released && v.env<.00005f) {v.note=-1;continue;}
            float a=0,b=0;
            for(int x=0;x<columns;++x) {
                a+=mix[x]*v.a[x].tick();
                b+=(1-mix[x])*v.b[x].tick();
            }
            out.l+=(a+.72f*b)*v.env;
            out.r+=(b+.72f*a)*v.env;
        }
        return {.93f*std::tanh(out.l*gain),.93f*std::tanh(out.r*gain)};
    }
};
}
