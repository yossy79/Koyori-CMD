# Koyori-CMD

**Put your voice in control.**

[日本語](README.md) · [API](docs/API.md) · [Examples](examples) · [Apache-2.0](LICENSE)

Recognize Japanese voice commands on an ESP32-S3 with Arduino. Register kana readings and map multiple phrases to one action. The library processes speech on the device and reports a command ID and similarity score at the end of an utterance. It needs no network, PSRAM or retraining. Recognition is limited to your command dictionary.

## Get started

1. Install **esp32 by Espressif Systems 3.3.7** in the Arduino IDE Boards Manager.
2. Choose **Code → Download ZIP** on GitHub. In Arduino IDE, select **Sketch → Include Library → Add .ZIP Library**.
3. For AtomS3 Lite, select **ESP32S3 Dev Module**, 8 MB flash, Default 8 MB partition scheme, PSRAM disabled, USB CDC On Boot enabled and Hardware CDC and JTAG.
4. Open **File → Examples → Koyori-CMD**. Uploading replaces the sketch on the board.

| Example | What it does |
|---|---|
| [Basic](examples/Basic/Basic.ino) | Checks dictionary registration and feeds silence. No microphone input. |
| [SerialPCM](examples/SerialPCM/SerialPCM.ino) | Recognizes はい, ありがとう and お願いします, including longer variants, over USB. |
| [WakeWord](examples/WakeWord/WakeWord.ino) | Say おはようございます, pause, then finish one command within four seconds of audio. |
| [OfflineRobot](examples/OfflineRobot/OfflineRobot.ino) | Talk to a small robot, ask for a fortune or play rock-paper-scissors. |

## Try the talking robot

With power off, connect an Atomic EchoBase to an AtomS3 Lite. Install these two additional libraries, then upload **OfflineRobot**.

[Koyori-TTS Nano (latest release recommended)](https://github.com/yossy79/Koyori-TTS-Nano/releases/latest) + [M5Atomic-EchoBase 1.0.2](https://github.com/m5stack/M5Atomic-EchoBase)

When the LED turns green, say **名前は？** (What's your name?). Wait for **こよりです！** (I'm Koyori!). Try **じゃんけんしよう** to start a game. After the prompt, say **私はチョキ** (scissors), then **もう一回** to play again. Say **おやすみ** to sleep and **おきて** to wake up.

Green means ready, blue indicates speech, orange indicates a reply, cyan means the robot is waiting for a move, purple means sleep and a red flash indicates rejection. If the LED stays magenta at startup, power down and check the base. Recognition pauses during playback. The robot uses a fixed dialogue state machine. Only this example requires speech synthesis.

## Register commands

```cpp
#include <KoyoriCMD.h>

KoyoriCMD<8> cmd;

void onCommand(const koyoricmd::Result& r, void*) {
  if (!r.accepted) return;
  Serial.printf("ID %u  score %.2f\n", r.id, r.confidence);
}

void setup() {
  Serial.begin(115200);
  if (!cmd.add(1, "あかりをつけて") ||
      !cmd.add(1, "でんきをつけて") ||
      !cmd.add(2, "あかりをけして")) {
    cmd.clear();
    Serial.println("Invalid dictionary");
    return;
  }
  cmd.threshold(0.68f);
  cmd.onResult(onCommand);
}

void onAudio(const int16_t* pcm, size_t samples) {
  cmd.feed(pcm, samples);
}

void loop() {
  // Call onAudio from your microphone read loop.
}
```

Call `onAudio` from your microphone read loop with **16 kHz signed 16-bit mono PCM**, including silence. A block of 160 samples represents 10 ms. Supply the microphone driver for your board.

The example uses three of eight reading slots. Both あかりをつけて and でんきをつけて select ID 1 (lights on). あかりをけして selects ID 2 (lights off). Write readings as pronounced, e.g. なまえわ for 名前は. Check each registration for failure.

Always check `accepted` before acting. Rejected results still carry the closest ID. Raise the threshold to reduce false triggers or lower it to catch more commands. Distinct, longer phrases are easier to separate than short, similar words.

## Send a WAV file

Upload SerialPCM, close the serial monitor and replace COM3 with your port. Use an uncompressed WAV in the format above.

```sh
python -m pip install pyserial
python tools/send_wav.py COM3 voice.wav
```

The script prints ACCEPT or REJECT with the ID, score and kana hypothesis. Silence alone normally produces no result.

## Build from the repository root

```sh
arduino-cli core install esp32:esp32@3.3.7
arduino-cli compile --library . -b esp32:esp32:esp32s3:FlashSize=8M,PartitionScheme=default_8MB,PSRAM=disabled,CDCOnBoot=cdc examples/Basic
pio run -e basic -e serial -e wake
```

For the PlatformIO robot build, install the two dependencies in `lib/KoyoriNano` and `lib/M5Atomic-EchoBase`, each with its own `library.properties` at the top level. Run `pio run -e robot`. Initial dependency installation requires internet access.

## License

The code and bundled acoustic model are covered by the [Apache License 2.0](LICENSE). See [NOTICE](NOTICE) for dataset attribution. Optional libraries have separate licenses.
