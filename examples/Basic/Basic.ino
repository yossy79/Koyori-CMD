#include <KoyoriCMD.h>

KoyoriCMD<8> commands;  // global storage, one entry per pronunciation

void onCommand(const koyoricmd::Result& result, void*) {
    if (result.accepted) Serial.printf("Command %u\n", result.id);
    else Serial.printf("Rejected, candidate %u\n", result.id);
    Serial.printf("Kana %s, similarity %.3f\n", result.kana, result.confidence);
}

void setup() {
    Serial.begin(115200);
    bool ok = commands.add(1, "おはよお") &&
              commands.add(1, "おはようございます") &&
              commands.add(2, "おやすみ") &&
              commands.add(2, "おやすみなさい");
    if (!ok) Serial.println("Invalid dictionary");
    commands.onResult(onCommand);
    commands.threshold(0.65f);
}

void loop() {
    // Replace with your microphone driver. 160 zero samples simulate 10 ms of silence.
    static const int16_t silence[160] = {};
    commands.feed(silence, 160);
    delay(10);
}
