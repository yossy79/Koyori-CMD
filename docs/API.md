# Koyori-CMD API

[日本語](../README.md) · [English](../README.en.md)

## KoyoriCMD<N>

`#include <KoyoriCMD.h>`

固定容量の認識器です。グローバルまたはstaticで確保し、同一タスクで使用します。コールバック内で辞書の変更や再入力は行わないでください。

Use one task and static storage. The engine cannot be copied. It reserves 16,384 bytes of working storage plus metadata and approximately 52 bytes per reading on ESP32-S3. Capacity defaults to 32 readings, including aliases. Do not re-enter the engine from callbacks.

| Method | 日本語 | English |
|---|---|---|
| `bool add(uint16_t id, const char* reading)` | 全角かな1〜48文字をコピー。異なる読みを同一IDに登録できます。 | Copies 1–48 supported UTF-8 kana. Returns false on null, empty, unsupported, duplicate or over-capacity input. |
| `size_t count()` | 登録した読みの数 | Number of readings |
| `void clear()` | 辞書を消去してリセット | Clear dictionary and reset stream |
| `bool threshold(float t)` | 0〜1、初期値0.60。範囲外とNaNは無効 | Accept at or above t. Invalid values return false. |
| `void onResult(fn, context)` | 同期通知。第2引数は省略可能 | Set callback and optional context pointer |
| `bool feed(const int16_t* pcm, size_t samples)` | 16 kHz、モノラル、サンプル数を指定。無音も送ります。 | Signed 16-bit PCM. False for an empty dictionary or null input with nonzero length. May trigger multiple callbacks. |
| `bool finish()` | ファイル末尾に800 msの無音を追加してリセット | Append silence and reset. No forced event. False for an empty dictionary. |
| `void reset()` | 辞書と設定を維持し、認識履歴と時計を初期化 | Clear stream state and sample clock only |
| `bool inSpeech()` | かなの候補が蓄積中かを返す | True while symbols are pending. This is not an energy detector. |

漢字、記号、空白は使用できません。カタカナはひらがなに変換されます。「を」は「お」、「づ」は「ず」になり、「ー」は直前の母音に展開できる場合に使えます。正規化後の重複は登録できません。

Use phonetic kana without spaces, kanji or punctuation. Katakana is converted to hiragana. Normalization includes を → お, づ → ず and vowel extension for supported long-vowel marks. Duplicate detection uses the normalized reading.

## koyoricmd::Result

`void callback(const koyoricmd::Result& result, void* context)`

| Field | 日本語 | English |
|---|---|---|
| `accepted` | 動作を実行してよいかの判定 | Check this before using the ID. |
| `id`, `index` | 候補IDと0始まりの登録順 | Candidate ID and zero-based registration index, even on rejection. First registration wins ties. |
| `confidence` | 0〜1の類似度。確率ではありません。 | Normalized similarity, not a probability |
| `kana` | 認識したかな。保存する場合はコールバック内でコピーします。 | Borrowed UTF-8 hypothesis valid only during the callback |
| `samples` | リセットから確定までのサンプル数 | Decision position at 16 kHz including silence from finish() |
| `truncated` | 96記号で打ち切り、棄却 | Always rejected if the decoded sequence reaches 96 symbols |

## 終端と照合 / Endpoint and matching

発話中の長い間は別の発話として扱われる場合があります。短いコマンドが別のコマンドの先頭にある場合は、終端を短くしすぎないでください。

Long pauses can split an utterance. Leave room for pauses when one command starts with another.

- `endpointSteps(unsigned steps)` — CTC blank の連続数。Accepts 1–40 consecutive blank steps, default 18. Returns false outside the range.
- `quickExact(bool on)` — 早期確定。Off by default. At 12 blank steps, a complete 3–8 symbol match can trigger early if all matching prefixes share the same ID.
- `weighted(bool on)` — 重み付き編集距離。Enabled by default. Uses sound similarity and acoustic margins. Disable for uniform edit costs.
- `fastMean(bool on)` — 入力特徴量の平均を速く更新します。Off by default. Switches the moving average factor from 1/128 to 1/32.
