# ハンズオン第12回：光って鳴るクリスマスオーナメント（配布コード）

Seeed Studio XIAO を使った電子工作ハンズオン用の配布プロジェクトです。
2種類のハードウェア構成（計5台）で**同じアプリ・無線通信コード**を動かし、**Grove コネクタ2つ**につないだセンサや LED を自分で改造してクリスマスオーナメントを作ります。

> **B3生のみなさんへ**: 基本的に編集するのは [src/user_grove.cpp](src/user_grove.cpp) の **1ファイルだけ** です！

---

## 1. ファイル構成

```text
handson-2026-soldering12/
├── platformio.ini              # ビルド設定（esp32c6 / esp32s3 の2ターゲット）
├── include/
│   ├── board_pins.h            # ターゲット自動切り替えヘッダ
│   ├── board_esp32c6.h         # ターゲットA（ESP32C6）のピン定義
│   ├── board_esp32s3.h         # ターゲットB（ESP32S3）のピン定義
│   ├── audio_output.h          # オーディオ出力の共通インターフェース
│   └── ornament_api.h          # play_chime() や send_wireless_event() の宣言
└── src/
    ├── user_grove.cpp          # ★ここを改造する！Grove 1 / 2 と無線受信時の動作
    ├── main.cpp                # 起動・テストコマンド・メインループ
    ├── ornament_wireless.cpp   # 全5台共通の無線通信（ESP-NOW ブロードキャスト）
    ├── audio_common.cpp        # バックグラウンド再生タスク・チャイム音生成・音量制御
    ├── audio_max98357a.cpp     # ターゲットA用：MAX98357A (標準I2S) ドライバ
    └── audio_pdm_speaker.cpp   # ターゲットB用：Groveスピーカー (PDM DAC) ドライバ
```

---

## 2. ハードウェア配線一覧

### オーディオ出力（ターゲット別）

| ターゲット | ボード | スピーカー / アンプ | XIAO 側ピン配線 | 音量調整 |
| :--- | :--- | :--- | :--- | :--- |
| **ターゲット A**（4台） | XIAO ESP32C6 | MAX98357A（I2S D級アンプ） | `DIN`=`D10 (GPIO18)`, `BCLK`=`D9 (GPIO20)`, `LRC`=`D8 (GPIO19)`, `SD`=`3V3`, `VIN`=`5V`（`GAIN`未接続） | ソフト音量（初期 `0.25`） |
| **ターゲット B**（1台） | XIAO ESP32S3 | Grove スピーカー（107020001） | `D0 (GPIO1)` → `1kΩ` → `SIG(黄)`, `SIG`–`GND` 間に `0.1μF`, `VCC`=`5V` | 基板上のつまみ（ソフト `1.0`） |

### 拡張用 Grove コネクタ × 2（全5台共通）

| Grove ポート | 1番ピン（黄線） | 2番ピン（白線） | 3番（赤）/ 4番（黒） | コード上の定数名 | 主な用途 |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Grove 1** | `D5`（`SCL`） | `D4`（`SDA`） | `3V3` / `GND` | `GROVE1_PIN`（黄）<br>`GROVE1_PIN_WHITE`（白） | デジタル入出力（ボタン / LED 等）<br>I2C モジュール（OLED / 温湿度等） |
| **Grove 2** | C6: `D0` / S3: `D8` | C6: `D1` / S3: `D9` | `3V3` / `GND` | `GROVE2_PIN`（黄）<br>`GROVE2_PIN_WHITE`（白） | デジタル入出力（LED / NeoPixel / センサ等）<br>**アナログセンサ（`analogRead`）**<br>I2C モジュール（`grove2_use_i2c()` を併用） |

> **センサ接続のヒント**:
> - **アナログセンサ**（光センサ・回転角センサ等）は **Grove 2** に接続して `analogRead(GROVE2_PIN)` で読み取ってください（Grove 1 の `D4`/`D5` は ESP32C6 で ADC 非対応です）。
> - **I2C モジュール**は **Grove 1 / Grove 2 のどちらでも利用可能**です（Grove 2 に挿した場合は `setup` の先頭で `grove2_use_i2c();` を呼んでください）。なお、XIAO ESP32C6 は汎用ハードウェア I2C が1系統のみのため、I2C モジュールを2個同時に使う場合は **Grove I2C ハブ**で1つのポートから分岐してください。

---

## 3. ビルド・書き込み・動作確認

### VS Code の PlatformIO IDE 拡張で書き込む

1. VS Code の「フォルダーを開く」で、`platformio.ini` があるこのリポジトリのフォルダーを開きます。
2. 拡張機能ビューで、ワークスペースの推奨拡張機能 **PlatformIO IDE**（`platformio.platformio-ide`）をインストールし、初回セットアップの完了を待ちます。このリポジトリは拡張が管理する PlatformIO Core と、利用できる場合は同梱の Python を使う設定です。`pio` コマンドの別途インストールや PATH の設定は不要です。
3. 書き込む XIAO を1台、データ通信対応の USB ケーブルでつなぎます。
4. VS Code 左側の PlatformIO アイコンをクリックし、**PROJECT TASKS** で次のうち基板に合う **Upload** をクリックします。書き込み時にビルドも行います。初回は必要なパッケージがダウンロードされます。
   - **XIAO ESP32C6** → **esp32c6 → General → Upload**
   - **XIAO ESP32S3** → **esp32s3 → General → Upload**
5. ターミナルに `SUCCESS` と表示されたら書き込み完了です。同じターゲットの **General → Monitor** でシリアルモニタを開けます（115200 bps）。

対象の環境が表示されない場合は、VS Code 下部の環境名をクリックして `esp32c6` または `esp32s3` を選びます。

[PlatformIO IDE for VS Code 公式ドキュメント](https://docs.platformio.org/en/stable/integration/ide/vscode.html#project-tasks)

#### Python の初期化で止まる場合

- 同梱の Python が使えない環境では、Python 3.10 以上と `venv` が必要です。Debian / Ubuntu 系では `python3-venv` を用意してください。Python を入れた後は VS Code を終了して開き直します。 [PlatformIO の Python インストール手順](https://docs.platformio.org/en/stable/faq/install-python.html)

`ModuleNotFoundError: No module named 'certifi'` が表示される場合や、エラーに削除済みの Python のパスが出る場合は、PlatformIO の専用環境 `penv` を作り直します。

1. VS Code のウィンドウをすべて閉じます。
2. Windows ではエクスプローラーのアドレスバーに `%USERPROFILE%\.platformio` を入力します。macOS / Linux ではホームフォルダーの `.platformio` を開きます。
3. 中にある **`penv` フォルダーだけ** を `penv-backup` などの未使用の名前に変更します。
4. VS Code でリポジトリのフォルダーを開き、PlatformIO IDE の初期設定が終わってから、対象の基板の **Upload** を実行します。

[PlatformIO の仮想環境の復旧手順](https://docs.piolabs.com/get-started/install/installer-script)

### CLI で書き込む場合

```bash
# ターゲットA（XIAO ESP32C6 + MAX98357A）へ書き込み
pio run -e esp32c6 -t upload

# ターゲットB（XIAO ESP32S3 + Grove スピーカー）へ書き込み
pio run -e esp32s3 -t upload

# シリアルモニタを開く（どちらのボードも 115200 bps）
pio device monitor -b 115200
```

### 全5台の音出し・無線テスト手順

1. USB ケーブルを挿して起動すると、「We Wish You a Merry Christmas」の冒頭が流れ、以後10秒ごとに繰り返します。
2. シリアルモニタを開き、以下のキーを送って動作確認できます。
   - `c`: クリスマス曲を手動で再生
   - `1` / `2`: ジングルベル風 / きらきらベルのチャイムを再生
   - `s`: 他のオーナメントへ無線イベント（`id=1`）をブロードキャスト送信（受信した台はチャイムが鳴り、Grove 2 が点滅します）
   - `+` / `-`: ソフトウェア音量を `0.1` ずつ増減

---

## 4. Grove モジュール改造ガイド（Seeed Wiki サンプルの埋め込み方）

[src/user_grove.cpp](src/user_grove.cpp) には、2つの Grove コネクタに対応する関数スロットが用意されています。

- Grove 1 用：`grove1_setup()` / `grove1_loop()`
- Grove 2 用：`grove2_setup()` / `grove2_loop()`
- 無線受信時：`on_wireless_event(uint8_t event_id)`

### 基本の改造 3 ステップ

1. **Seeed Studio Wiki** で使いたい Grove モジュールのページを開き、Arduino サンプルコードを見る。
2. サンプルコード内のピン番号（例：`const int buttonPin = 2;`）を **`GROVE1_PIN`** または **`GROVE2_PIN`** に読み替える。
3. サンプルの `setup()` の中身を `grove1_setup()`（または `grove2_setup()`）に、`loop()` の中身を `grove1_loop()`（または `grove2_loop()`）に貼り付ける。

> 音声再生と無線受信は裏の専用タスクで動いているため、サンプルコード内の `delay(...)` をそのまま貼っても音がブツブツ切れません。

---

### すぐ試せる改造レシピ例

#### レシピ①：Grove 1 のボタン / タッチセンサで音を鳴らし、みんなのオーナメントも鳴らす

```cpp
void grove1_setup() {
    pinMode(GROVE1_PIN, INPUT);
}

void grove1_loop() {
    if (digitalRead(GROVE1_PIN) == HIGH) {
        play_chime(1);           // 自分のスピーカーでジングルベル風チャイムを鳴らす
        send_wireless_event(1);  // 周囲のオーナメントにも無線で合図を送る
        delay(300);              // チャタリング防止・連打防止
    }
}
```

#### レシピ②：Grove 2 の LED / フルカラー LED（WS2813）を光らせる

**単色 Grove LED の場合**（ライブラリ不要）：

```cpp
void grove2_setup() {
    pinMode(GROVE2_PIN, OUTPUT);
}

void grove2_loop() {
    digitalWrite(GROVE2_PIN, HIGH);
    delay(500);
    digitalWrite(GROVE2_PIN, LOW);
    delay(500);
}
```

**Grove RGB LED（WS2813 / NeoPixel 等）の場合**：
1. `platformio.ini` の `[env]` セクションにライブラリを追加する：
   ```ini
   lib_deps =
       adafruit/Adafruit NeoPixel
   ```
2. `src/user_grove.cpp` の先頭に `#include <Adafruit_NeoPixel.h>` を追加して実装する：
   ```cpp
   Adafruit_NeoPixel strip(1, GROVE2_PIN, NEO_GRB + NEO_KHZ800);

   void grove2_setup() {
       strip.begin();
       strip.setBrightness(40);
       strip.show();
   }

   void grove2_loop() {
       strip.setPixelColor(0, strip.Color(255, 40, 40)); // 赤（クリスマスカラー）
       strip.show();
       delay(500);
       strip.setPixelColor(0, strip.Color(20, 220, 40)); // 緑
       strip.show();
       delay(500);
   }
   ```

#### レシピ③：Grove 1 または Grove 2 に I2C センサや OLED ディスプレイをつなぐ

Grove 1 は **1番(黄)=`SCL` (`D5`), 2番(白)=`SDA` (`D4`)** に配線されているため、標準の `Wire.begin()`（引数なし）がそのまま動きます。Grove 2 に I2C モジュールをつなぐときは、最初に `grove2_use_i2c();` を1行追加してください。

```cpp
#include <Wire.h>

// Grove 1 で I2C を使う場合
void grove1_setup() {
    Wire.begin(); // D4 (SDA) / D5 (SCL) が自動で選ばれる
    // あとは Seeed Wiki の I2C センサ初期化コードをそのまま書くだけ
}

// Grove 2 で I2C を使う場合
void grove2_setup() {
    grove2_use_i2c(); // I2C のピンを Grove 2（黄=SCL / 白=SDA）へ切り替え
    Wire.begin();
}
```

#### レシピ④：Grove 2 にアナログセンサ（光センサ・回転角センサ等）をつなぐ

```cpp
void grove2_setup() {
    // analogRead() は pinMode() 不要
}

void grove2_loop() {
    int val = analogRead(GROVE2_PIN); // 0〜4095 の値が読める
    if (val > 2500) {
        play_chime(2);
        delay(500);
    }
}
```
