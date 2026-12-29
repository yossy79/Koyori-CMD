#include <KoyoriCMD.h>

// Send signed little-endian PCM16 at 16000 Hz, mono, without a WAV header.
// USB CDC, 320 bytes per packet. Wait for OK before sending the next packet.
KoyoriCMD<16> cmd;
int16_t pcm[160];

void report(const koyoricmd::Result& r, void*) {
    Serial.printf("%s id=%u score=%.4f kana=%s\n",
                  r.accepted ? "ACCEPT" : "REJECT", r.id, r.confidence, r.kana);
}
void setup() {
    Serial.setRxBufferSize(4096);
    Serial.begin(115200);
    cmd.add(1, "はい");
    cmd.add(2, "ありがとお");
    cmd.add(2, "ありがとおございます");
    cmd.add(3, "おねがいします");
    cmd.add(3, "よろしくおねがいします");
    cmd.onResult(report);
}
void loop() {
    if (Serial.available() < int(sizeof(pcm))) { delay(1); return; }
    if (Serial.readBytes(reinterpret_cast<char*>(pcm), sizeof(pcm)) == sizeof(pcm)) {
        cmd.feed(pcm, 160);
        Serial.println("OK");
    }
}
