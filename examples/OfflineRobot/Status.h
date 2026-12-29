#pragma once
#include <Arduino.h>
struct Status {
    enum Mode { Starting, Idle, Speech, Talking, Rejected, Game, Sleeping, Error, Off };
    Mode current=Off;
    uint32_t rejectedAt=0;
    Mode idle(bool sleeping,bool game) const {return sleeping?Sleeping:game?Game:Idle;}
    void show(Mode next){
        if(next==current)return;
        static const uint8_t rgb[][3]={
            {12,12,12},{0,26,0},{0,5,48},{45,16,0},{50,0,0},
            {0,26,27},{5,0,9},{36,0,14},{0,0,0}};
        current=next;
        rgbLedWrite(35,rgb[next][0],rgb[next][1],rgb[next][2]);
    }
    void reject(){rejectedAt=millis();show(Rejected);}
    bool holding() const{return current==Rejected && uint32_t(millis()-rejectedAt)<550;}
};
static Status status;
