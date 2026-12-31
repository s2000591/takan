#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace loom {
// An original, knot-resolution design. Each pixel is one pile colour.
// Mirroring the quadrant keeps corners and curvilinear details exactly paired.
struct Rug {
    static constexpr int width=384,height=608;
    enum Dye { Indigo, Madder, Linen, Gold, Teal, Sky, Rose, Ink, Moss, Count };
    static constexpr unsigned palette[Count]={
        0x15233e,0x972d32,0xf6e1b5,0xd49745,0x176369,0x89babc,0xda6550,0x0d1528,0x77865a
    };
    static constexpr float weight[Count]={.04f,.93f,.16f,.74f,.25f,.37f,.98f,.02f,.65f};
    std::array<uint8_t,width*height> pixels{};
    std::array<float,32*16> blend{};
    int version;
    void put(int x,int y,int c){
        if(x>=0&&x<width/2&&y>=0&&y<height/2)pixels[y*width+x]=uint8_t(c);
    }
    void disc(double x,double y,double r,int c){
        for(int j=int(y-r);j<=y+r;j++)for(int i=int(x-r);i<=x+r;i++)
            if((x-i)*(x-i)+(y-j)*(y-j)<=r*r)put(i,j,c);
    }
    void flower(double x,double y,int r,int colour,int n=8){
        for(int pass=0;pass<2;pass++)for(int j=0;j<n;j++){
            double a=6.283185307*j/n;
            disc(x+.64*r*std::cos(a),y+.64*r*std::sin(a),.35*r+.85-pass,pass?colour:Ink);
        }
        disc(x,y,.49*r,Ink);disc(x,y,.38*r,Gold);disc(x,y,.21*r,Madder);
    }
    void vine(double x,double y,double angle,double radius,int colour,int dir){
        // Tapered spiral with a flowering end and alternating leaves.
        for(int pass=0;pass<2;pass++)for(int j=0;j<=300;j++){
            double t=j/300.,a=angle+dir*6.8*t,r=radius*(1-.83*t);
            double u=x+r*std::cos(a),v=y+r*std::sin(a);
            disc(u,v,pass?.84:1.75,pass?colour:Ink);
            if(pass&&j%34==14&&j<230){
                double b=a+dir*(j%68==14?.53:2.6);
                for(int l=0;l<=10;l++)disc(u+l*std::cos(b),v+l*std::sin(b),2.6*std::sin(.314*l),j%68==14?Moss:Sky);
            }
            if(pass&&j==300)flower(u,v,7,Linen,6);
        }
    }
    void medallion(double x,double y,double rx,double ry,int ground,int lobes){
        for(int j=0;j<height/2;j++)for(int i=0;i<width/2;i++){
            double u=(i-x)/rx,v=(j-y)/ry,a=std::atan2(v,u);
            double d=std::sqrt(u*u+v*v)/(1+.085*std::cos(lobes*a)+.026*std::cos(2*lobes*a));
            if(d>1)continue;
            int c=d>.982?Ink:d>.963?Gold:d>.94?Linen:d>.916?Ink:d>.80?ground:
                  d>.78?Gold:d>.755?Ink:d>.58?Teal:d>.558?Linen:d>.53?Ink:
                  d>.417?Madder:d>.39?Gold:d>.35?Ink:d>.15?ground:Gold;
            if(d>.59&&d<.73&&std::abs(std::cos(lobes*a))<.17)c=Sky;
            put(i,j,c);
        }
        for(int i=0;i<2*lobes;i++){
            double a=3.14159265359*i/lobes;
            double m=1+.085*std::cos(a*lobes)+.026;
            flower(x+rx*.86*m*std::cos(a),y+ry*.86*m*std::sin(a),5,i%2?Rose:Linen,6);
            if(i%2==0)flower(x+rx*.28*std::cos(a),y+ry*.28*std::sin(a),6,Sky,5);
        }
        flower(x,y,int(rx*.165),Linen);
    }
    explicit Rug(int variant):version(variant){
        int bg=std::array<int,4>{Madder,Indigo,Teal,Ink}[variant];
        int centre=variant==0?Indigo:Madder;
        pixels.fill(uint8_t(bg));
        for(int j=0;j<5;j++)for(int i=0;i<3;i++){
            double u=65+55*i+(j%2)*16,v=78+51*j+4*(i%2);
            vine(u,v,.78*(j+variant),35+variant*2,Gold,(i+j)%2?1:-1);
            flower(u+18,v-18,8+(i+j+variant)%4,(j+i)%2?Rose:Sky);
        }
        // Quarter medallion, pendant and central rosette.
        medallion(46,46,87,118,centre,8+variant*2);
        for(int j=99;j<231;j++){disc(191.5,j,2,Ink);disc(191.5,j,1,Gold);}
        flower(191.5,105,10,Linen);
        medallion(191.5,139,23,32,centre,6);
        medallion(191.5,303.5,90+variant*3,125-variant*4,centre,12-2*variant);
        for(int y=0;y<height/2;y++)for(int x=0;x<width/2;x++){
            int d=std::min(x,y);
            if(d>=48)continue;
            int u=x<y?y:x;
            int c=d<2||d==12||d==35||d==46?Ink:
                  d==3||d==10||d==37||d==44?Gold:
                  d==5||d==42?Linen:d<12||d>35?Teal:Indigo;
            if((d==7||d==40)&&u%6<3)c=Linen;
            if(d>12&&d<35&&std::abs(d-23-6*std::sin((u-23)*.1122))<1.1)c=Gold;
            put(x,y,c);
        }
        for(int side=0;side<2;side++)for(int i=0;i<=(side?10:6);i++){
            int p=23+28*i;
            flower(side?23:p,side?p:23,i%2?7:10,i%2?Sky:Rose,i%2?6:8);
        }
        for(int y=0;y<height;y++)for(int x=0;x<width;x++){
            int k=y*width+x;
            pixels[k]=pixels[std::min(y,height-1-y)*width+std::min(x,width-1-x)];
            blend[(y/19)*16+x/24]+=weight[pixels[k]]/(19*24);
        }
        // Expand the contrast of local dye averages, preserving intermediate shades.
        for(auto& v:blend)v=std::clamp(.5f+2.35f*(v-.5f),0.f,1.f);
    }
};
inline const Rug& rug(int index){
    static const Rug designs[]={Rug(0),Rug(1),Rug(2),Rug(3)};
    return designs[std::clamp(index,0,3)];
}
}
