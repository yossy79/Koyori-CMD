#pragma once
#include <stdint.h>
// Polyphase low-pass (48 taps, 7.1 kHz cutoff, 48 kHz intermediate rate).
struct MicConverter {
    int16_t ring[24]={};
    int pos=0;
    void push(int16_t x){ring[pos]=x;pos=(pos+1)%24;}
    int16_t output(bool odd)const{
        static constexpr int16_t h[]={11,84,-102,-138,413,-13,-958,831,1387,-3073,-628,13537,18641,5923,-3669,-643,1795,-400,-669,425,123,-201,24,69};
        int64_t sum=0;
        for(int j=0;j<24;++j)sum+=int32_t(ring[(pos+23-j)%24])*h[odd?23-j:j];
        sum>>=15;
        return int16_t(sum<-32768?-32768:sum>32767?32767:sum);
    }
    void convert(const int16_t *stereo,int16_t *mono){
        for(int i=0;i<240;i+=3){
            push(stereo[2*i]);*mono++=output(false);
            push(stereo[2*i+2]);*mono++=output(true);
            push(stereo[2*i+4]);
        }
    }
};
