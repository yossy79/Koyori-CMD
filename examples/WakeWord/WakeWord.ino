#include <KoyoriCMD.h>

// Speak the wake phrase, pause, then say ONE command within four seconds.
// Replace Serial PCM input with a microphone for standalone use.
KoyoriCMD<8> cmd;
uint64_t armedUntil=0;
int16_t pcm[160];

void handle(const koyoricmd::Result& r, void*) {
    if (!r.accepted) return;
    if (r.id==1) {
        armedUntil=r.samples+4*16000;
        Serial.println("ARMED");
    } else if (r.samples<=armedUntil) {
        armedUntil=0;
        Serial.printf("COMMAND %u\n",r.id);
    }
}
void setup(){
    Serial.setRxBufferSize(4096);
    Serial.begin(115200);
    cmd.add(1,"おはよおございます");
    cmd.add(2,"はい");
    cmd.add(3,"わかりました");
    cmd.add(4,"ありがとお");
    cmd.threshold(0.65f);
    cmd.onResult(handle);
}
void loop(){
    if (Serial.available()<int(sizeof(pcm))) { delay(1); return; }
    if (Serial.readBytes(reinterpret_cast<char*>(pcm),sizeof(pcm))==sizeof(pcm)){
        cmd.feed(pcm,160);
        Serial.println("OK");
    }
}
