#include <Arduino.h>
#include <new>
#include <M5EchoBase.h>
#include <KoyoriCMD.h>
#include <KoyoriNano.h>
#include "Dialogue.h"
#include "MicConverter.h"

#include "Workspace.h"
#include "Status.h"
static Workspace work;
static robot::Dialogue dialogue;
static M5EchoBase base;
static MicConverter converter;
static bool ready=false, pending=false;
static robot::Intent intent;
static int16_t stereo[480],mono[160];
static int peak=0;
static unsigned adc=100,hot=0,hold=0;
static uint32_t frames=0;
static void monitorMic(){
    unsigned blockPeak=0,hits=0;
    for(int j=0;j<240;j++){
        unsigned v=abs(int(stereo[2*j]));
        if(v>blockPeak)blockPeak=v;
        hits+=v>=32760;
    }
    if(hold)--hold;
    hot+=hits;
    if(hot>=4){
        if(adc==100 && base.setMicAdcVolume(95))adc=95;
        hold=2000;hot=0;
    }else if(!hold && adc==95 && blockPeak<4000 && !work.asr.inSpeech()){
        if(base.setMicAdcVolume(100))adc=100;
    }
    if(frames%100==99)hot=0;
}
static uint32_t lastReply=0;
static void heard(const koyoricmd::Result& r, void*){
    if(pending)return;
    if(!r.accepted)status.reject();
    // Avoid talking back to every noise fragment. The game accepts short hands.
    if(!r.accepted && (millis()-lastReply<4500 || strlen(r.kana)<9 || peak<250))return;
    intent=r.accepted?robot::Intent(r.id):robot::Unknown;
    pending=true;
}
static bool listenAgain(){
    new(&work.asr) Listener;
    for(auto a:robot::aliases)if(dialogue.enabled(a.id) && !work.asr.add(a.id,a.text))return false;
    work.asr.endpointSteps(26);
    work.asr.quickExact(true);
    work.asr.threshold(0.68f);
    work.asr.onResult(heard);
    converter=MicConverter{};
    pending=false;peak=0;
    return true;
}
static bool audioOut(const int16_t* p,int length){
    while(length>0){
        const int n=length>240?240:length;
        for(int j=0;j<n;j++)stereo[2*j]=stereo[2*j+1]=p[j];
        if(!base.play((const uint8_t*)stereo,n*4,false))return false;
        p+=n;length-=n;
    }
    return true;
}
static void answer(){
    pending=false;
    const char* reply=dialogue.reply(intent,esp_random());
    if(!reply){peak=0;return;}
    // feed() has returned. No callback can observe this workspace during TTS.
    if(intent!=robot::Unknown)status.show(Status::Talking);
    work.asr.~Listener();
    new(&work.tts) KoyoriNano;
    base.setMute(false);
    bool ok=work.tts.begin(audioOut) && work.tts.say(reply);
    {
        memset(stereo,0,sizeof(stereo));
        for(int i=0;i<18;i++)base.play((const uint8_t*)stereo,sizeof(stereo),false);
        base.setMute(true);
    }
    work.tts.~KoyoriNano();
    {
        // Discard queued capture and acoustic tail. No inference while speaking.
        uint32_t until=millis()+420;
        while(int32_t(until-millis())>0)base.record((uint8_t*)stereo,sizeof(stereo));
    }
    ready=listenAgain();
    lastReply=millis();
    status.show(!ready || !ok ? Status::Error : status.idle(dialogue.sleeping,dialogue.waiting));
}
static void capture(){
    if(!base.record((uint8_t*)stereo,sizeof(stereo)))return;
    monitorMic();
    converter.convert(stereo,mono);
    peak=peak*97/100;
    for(auto x:mono)if(abs(int(x))>peak)peak=abs(int(x));
    work.asr.feed(mono,160);
    ++frames;
    if(pending)answer();
    else if(work.asr.inSpeech())status.show(Status::Speech);
    else if(!status.holding())status.show(status.idle(dialogue.sleeping,dialogue.waiting));
}
void setup(){

    status.show(Status::Starting);
    Wire.begin(38,39,100000);
    Wire.beginTransmission(0x18);bool codec=Wire.endTransmission()==0;
    Wire.beginTransmission(0x43);bool amp=Wire.endTransmission()==0;
    Wire.end();
    ready=codec&&amp&&base.init(24000,38,39,7,6,5,8,Wire);
    if(ready){
        base.setMute(true);bool volumeOK=base.setSpeakerVolume(65);base.setMicGain(ES8311_MIC_GAIN_12DB);
        ready=volumeOK && listenAgain();
    }
    status.show(ready ? Status::Idle : Status::Error);
}
void loop(){
    if(!ready){delay(500);return;}
    capture();
}
