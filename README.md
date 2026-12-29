# Koyori-CMD

**あなたの声で、動かそう。**

[English](README.en.md) · [API](docs/API.md) · [サンプル](examples) · [Apache-2.0](LICENSE)

ESP32-S3で日本語の音声コマンドを認識するArduinoライブラリです。「明かりをつけて」と「電気をつけて」に同じIDを割り当てれば、どちらの言い方でも同じ処理を呼び出せます。読みをかなで登録するだけで、モデルの再学習は不要です。

音声はマイコン内で処理します。ネット接続もPSRAMも使いません。登録した言葉の中から発話に近いものを選び、話し終わったところでIDとスコアを返します。自由な会話の文字起こしには対応していません。

## まず動かす

1. Arduino IDEのボードマネージャーで **esp32 by Espressif Systems 3.3.7** をインストールします。
2. このページの **Code → Download ZIP** で取得したファイルを、Arduino IDEの「ZIP形式のライブラリをインストール」から追加します。
3. AtomS3 Liteの場合は **ESP32S3 Dev Module**、Flash 8 MB、Partition Scheme Default 8 MB、PSRAM Disabled、USB CDC On Boot Enabled、USB Mode Hardware CDC and JTAGを選びます。
4. 「ファイル → スケッチ例 → Koyori-CMD」から目的に合う例を開きます。ボードへの書き込みで現在のスケッチは置き換わります。

| サンプル | 試せること |
|---|---|
| [Basic](examples/Basic/Basic.ino) | 無音を入力する最小構成です。ビルドと登録処理の確認用で、声には反応しません。 |
| [SerialPCM](examples/SerialPCM/SerialPCM.ino) | PCからWAVの音声を送り、「はい」「ありがとう」「お願いします」などを認識します。 |
| [WakeWord](examples/WakeWord/WakeWord.ino) | 「おはようございます」のあとにひと呼吸おき、音声上の4秒以内に確定したコマンドを1件受け付けます。 |
| [OfflineRobot](examples/OfflineRobot/OfflineRobot.ino) | マイクとスピーカーを使って挨拶、おみくじ、じゃんけんを楽しめます。 |

## AtomS3 Liteで会話する

電源を切ってAtomic EchoBaseを取り付け、次の2つのライブラリを追加してから **OfflineRobot** を書き込みます。

[Koyori-TTS Nano（最新版推奨）](https://github.com/yossy79/Koyori-TTS-Nano/releases/latest) + [M5Atomic-EchoBase 1.0.2](https://github.com/m5stack/M5Atomic-EchoBase)

緑のLEDが点灯したら「名前は？」と話しかけてみてください。「こよりです！」と返事をします。次は「じゃんけんしよう」と言って、掛け声のあとに「私はチョキ」。続けて「もう一回」と言うと再戦できます。「おやすみ」でスリープ、「おきて」で復帰します。

| 緑 | 青 | オレンジ | 水色 | 紫 | 赤 |
|---|---|---|---|---|---|
| 待機 | 発話を検出 | 応答中 | 手を待っています | スリープ | 棄却 |

返事の最中はマイク入力を認識しません。起動時に赤紫のままなら、電源を切ってベースの接続を確認してください。会話は登録した意図と状態に応じて進みます。音声合成はこのサンプルだけで使います。

## 自分のコマンドを登録する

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

マイクから読み取った **16 kHz・符号付き16 bit・モノラル** のPCMを、無音部分も含めて順番に `onAudio` に渡してください。160サンプルで10 msです。上の例にはマイクドライバーは含まれません。

- `KoyoriCMD<8>` の8は読みの上限です。上の例は2つのIDに対して3枠を使います。
- 「名前は」は「なまえわ」のように発音に合わせます。同じ読みを重複登録すると `add` は失敗します。
- スコアは読みの類似度です。誤作動が多ければ閾値を上げ、聞き逃しが多ければ下げてください。「つけて」と「けして」のような短い語には対象の名前を足すと区別しやすくなります。
- 棄却された結果にも候補IDが入ります。機器を動かす前に必ず `accepted` を確認してください。

## PCの音声ファイルで試す

SerialPCMを書き込み、シリアルモニターを閉じます。上記形式の非圧縮WAVと、お使いのポート名を指定します。

```sh
python -m pip install pyserial
python tools/send_wav.py COM3 voice.wav
```

`ACCEPT` または `REJECT`、ID、スコア、認識したかなが表示されます。無音だけでは通常、結果は返りません。

## コマンドラインでビルドする

リポジトリのルートで実行します。ツールや依存ライブラリの初回取得にはネット接続が必要です。

```sh
arduino-cli core install esp32:esp32@3.3.7
arduino-cli compile --library . -b esp32:esp32:esp32s3:FlashSize=8M,PartitionScheme=default_8MB,PSRAM=disabled,CDCOnBoot=cdc examples/Basic
pio run -e basic -e serial -e wake
```

PlatformIOで会話ロボットを使う場合は、上記の依存ライブラリを `lib/KoyoriNano` と `lib/M5Atomic-EchoBase` に置きます。各フォルダー直下に `library.properties` があることを確認し、`pio run -e robot` を実行します。

## ライセンス

コードと同梱の音響モデルは [Apache License 2.0](LICENSE) で配布します。[データの出典](NOTICE)と、別途導入するライブラリの利用条件もご確認ください。
