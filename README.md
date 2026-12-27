# ReviVerb QR ― デジタル・ルームシミュレーター・リバーブ

JUCE 8 で作った、初期のルームシミュレーション型デジタルリバーブを目指したエフェクトプラグインです。ReviVerb シリーズの1つです。

## このプラグインについて

- **名前**: ReviVerb QR（メーカー名: keiso、プラグインコード: RVQR）
- **形式**: VST3 と AU（Audio Unit）の両方をビルドします（＋ Standalone）
- **対応チャンネル**: モノラル入力／ステレオ入力対応、出力はステレオ
- **動作環境**: macOS 10.13（High Sierra）以降（Intel Mac）／ macOS 11（Big Sur）以降（Apple Silicon Mac）。ユニバーサルバイナリです。最低バージョンはビルド設定で 10.13 に固定しています（`CMAKE_OSX_DEPLOYMENT_TARGET=10.13`）

## 特徴

看板は「実在しそうな部屋の再現」と Freeze です。

- **モジュレーションなし**: 尾が揺れないので、ピアノやボーカルのピッチに色が付きません。コーラスで揺れる ReviVerb 224 とは正反対の設計です
- **Room Size が主役**: 部屋の体積（30〜30,000 m³）を変えると、初期反射の間隔と尾の長さが連動して変わります
- **Freeze**: 尾を無限に保持できます。ON でリバーブへの入力が閉じて尾が保たれ、OFF で通常の減衰に戻ります

## 商標について

本プラグインは、初期のルームシミュレーション型デジタルリバーブに着想を得た**独自の作品**です。特定のメーカーや製品と提携・公認の関係はありません。

## パラメーター

全パラメーターとも DAW からオートメーションできます。

| パラメーター | 範囲 | 初期値 | 説明 |
|---|---|---|---|
| Program | Room / Small Room / Hall / Space | Room | タンクの調整（尾の長さ倍率・初期反射の量）が切り替わります |
| Room Size | 30〜30,000 m³（対数） | 1,000 m³ | 部屋の体積。初期反射の間隔と尾の長さに連動します |
| Decay | 0.3〜20.0 秒（対数） | 2.0 秒 | メインコントロール。Freeze 中は無効です |
| Pre-Delay | 0〜250 ms | 10 ms | リバーブが始まるまでの遅れ |
| Bass Decay | 0.5〜2.0 倍 | 1.0 倍 | 低域だけの残響時間の倍率 |
| Damping | 2〜16 kHz | 9 kHz | 尾の高域の減衰の速さ（暗さ） |
| Density | 0〜100 % | 85 % | 拡散の強さ。低いと反射が粒立ちます |
| Low Cut | 20〜500 Hz | 60 Hz | 入力側のローカット |
| High Cut | 4〜20 kHz | 15 kHz | ウェット側のハイカット |
| Width | 0〜100 % | 100 % | 残響のステレオ幅 |
| Mix | 0〜100 % | 100 % | ドライ／ウェットのバランス。センドで使う想定の初期値です |
| Output | -24〜+12 dB | 0 dB | 最終音量 |
| Freeze | ON / OFF | OFF | 尾を無限に保持します |
| ON/OFF | ON / OFF | ON | 切り替えは約40msのクロスフェードで、バイパス中もリバーブ回路は回り続けます |
| Preset | 下表の20種 | Init | 選んだときにだけ Program を含む各パラメーターへ反映されます。表示中のプリセットをもう一度選ぶと、その値に戻ります |

## プリセット（Preset）

| Preset | 変更される値 | 想定 |
|---|---|---|
| Init | Program=Room、全パラメーターを初期値にリセット（Freeze も OFF） |  |
| Natural Vocal | Program=Room / Room Size 500 m³ / Decay 1.4 秒 | 自然なボーカルの部屋感 |
| Piano Room | Program=Room / Room Size 2,000 m³ / Decay 2.8 秒 / Density 90 % | ピアノの部屋鳴り |
| Large Hall | Program=Hall / Decay 6.0 秒 / Bass Decay 1.3 倍 | 大きなホール |
| Frozen Space | Program=Space / Decay 12.0 秒 | Freeze は自動では入りません。使うときに手動で ON にしてください |
| Small Vocal Booth | Program=Small Room / Room Size 80 m³ / Decay 0.8 秒 / Pre-Delay 0 ms / Density 90 % | 狭いボーカルブース |
| Drum Room | Program=Room / Room Size 300 m³ / Decay 1.1 秒 / Bass Decay 0.8 倍 / Damping 7 kHz | ドラムの部屋鳴り |
| Acoustic Guitar | Program=Room / Room Size 800 m³ / Decay 1.8 秒 / Pre-Delay 20 ms | アコースティックギター |
| Strings Hall | Program=Hall / Room Size 8,000 m³ / Decay 4.5 秒 / Bass Decay 1.2 倍 / Density 95 % | 弦楽のホール |
| Cathedral | Program=Hall / Room Size 20,000 m³ / Decay 9.0 秒 / Pre-Delay 40 ms / Bass Decay 1.5 倍 | 大聖堂 |
| Dark Ambient | Program=Space / Room Size 15,000 m³ / Decay 15.0 秒 / Damping 4 kHz / High Cut 8 kHz | 暗いアンビエント |
| Bright Air | Program=Small Room / Room Size 150 m³ / Decay 1.2 秒 / Damping 14 kHz / High Cut 18 kHz / Density 70 % | 明るく軽い空気感 |
| Living Room | Program=Small Room / Room Size 50 m³ / Decay 0.6 秒 / Damping 6 kHz | リビング |
| Wardrobe | Program=Small Room / Room Size 30 m³ / Decay 0.4 秒 / Damping 3 kHz / Density 90 % | 洋服ダンスの中（狭くて柔らかい） |
| Oil Tank | Program=Small Room / Room Size 35 m³ / Decay 2.2 秒 / Damping 15 kHz / High Cut 18 kHz / Density 100 % | 狭いのに硬く明るく、尾が長く鳴る |
| Cave | Program=Space / Room Size 5,000 m³ / Decay 7.0 秒 / Bass Decay 1.6 倍 / Damping 5 kHz / Density 95 % | 洞窟 |
| Railway Station | Program=Hall / Room Size 12,000 m³ / Decay 5.5 秒 / Pre-Delay 30 ms / Density 80 % | 駅のホーム |
| Swimming Pool | Program=Hall / Room Size 6,000 m³ / Decay 3.5 秒 / Damping 12 kHz / High Cut 17 kHz / Density 90 % | 屋内プール |
| Backyard | Program=Room / Room Size 200 m³ / Decay 0.9 秒 / Density 50 % / High Cut 10 kHz | 裏庭（屋外の反射） |
| Basilica | Program=Space / Room Size 30,000 m³ / Decay 14.0 秒 / Pre-Delay 60 ms / Bass Decay 1.4 倍 | 大聖堂級の広さ |

- Preset を選んだ後は各ノブは自由に動かせます。別の Preset に切り替えたときと、表示中の Preset をもう一度選んだときに値が再設定されます（ノブを動かした後に元のプリセットへ戻せます）。
- プロジェクトを読み込んだときに、保存されていたノブ位置がプリセットで上書きされることはありません。

## ユーザープリセットと A/B 比較（v1.1）

- **ユーザープリセット**: Preset のメニューから、今の設定に名前を付けて保存できます。保存したものは同じメニューに「User: （名前）」と表示され、呼び出しと削除も同じメニューから行えます。ファイルはユーザーのアプリケーションデータフォルダ内の `keiso/ReviVerb QR/User Presets` に保存されるので、DAW を閉じても残ります。Preset の選択状態そのものは保存されませんが、**Freeze の ON/OFF は保存・復元されます**（保持した尾も含めて「今の音」を保存する、という考え方です。ファクトリーの Frozen Space が Freeze を自動で入れないのとは扱いが違います）
- **A/B 比較**: 画面右上の A / B ボタンで、2つの設定を切り替えて聴き比べられます。編集中の設定は切り替え時に自動で保持され、まだ使っていない側は今の設定のコピーから始まります。A/B の内容は DAW のプロジェクト保存にも残ります
- **A → B コピー**: A と B の間にある「>」ボタンを押すと、A の内容が B にコピーされます（A が有効な側なら今の設定を先に A に取り込んでからコピー）。アクティブな側や今の音は変わりません

## ライセンス（Licence）

Copyright (C) 2026 keiso

本プロジェクトは **GNU Affero General Public License v3.0（AGPL-3.0）** の下で公開されています。全文はリポジトリ直下の `LICENSE` ファイルをご覧ください。

- 本プロジェクトは JUCE 8 を使用しており、その利用形態は JUCE の AGPLv3 オープンソースライセンスです。
- 本プラグインに対応するソースコード（Corresponding Source）は、このリポジトリそのものです。

## ビルドの仕組み

このプロジェクトを GitHub に置くと、`.github/workflows/build-mac.yml` により GitHub の Mac（macos-15-intel ランナー、ユニバーサルバイナリ）が自動でビルドします。JUCE 本体はビルド時に自動でダウンロードされます。ワークフローには、ビルド後に `vtool` で最低 macOS バージョン（minos）を Intel／Apple Silicon 別に確認し、読めなかった場合（空欄・解析不能）も含めて上限（Intel 10.13／Apple Silicon 11.0）を超えたら失敗させるステップが含まれています。

## 手順

### 1. Actions でビルドを実行する

- ファイルをアップロード（main ブランチへの push）すると自動でビルドが始まります
- 手動実行は、リポジトリの **Actions** タブ →「Build macOS plugin」→「Run workflow」
- 緑色のチェックマークが付けば成功です

### 2. 成果物をダウンロードする

1. Actions タブで完了した実行（run）を開きます
2. ページ下部の **Artifacts** から `ReviVerbQR-macOS` をダウンロードします（要GitHubログイン）
3. zip を展開すると、中に次の2つが入っています
   - `ReviVerb QR.vst3`
   - `ReviVerb QR.component`

### 3. Mac にインストールする

| ファイル | コピー先 |
|---|---|
| `ReviVerb QR.vst3` | `~/Library/Audio/Plug-Ins/VST3/` |
| `ReviVerb QR.component` | `~/Library/Audio/Plug-Ins/Components/` |

すでに古い版が入っている場合は、先に古い版を削除してからコピーしてください。

### 4. 隔離属性を外す（未署名ビルドのため必要）

ターミナルで次の2行を実行してください。

```sh
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"ReviVerb QR.vst3"
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"ReviVerb QR.component"
```


#### 毎回コマンドを入力しなくて済む方法（Automator のフォルダアクション）

一度設定しておくと、プラグインをコピー先フォルダへ入れた時点で隔離属性が自動で外れるので、上のコマンドを毎回入力しなくて済みます。

1. Automator を起動し、新規書類で「フォルダアクション」を選びます
2. 画面上部で、対象フォルダに `~/Library/Audio/Plug-Ins/VST3` を指定します
3. 左側のライブラリから「シェルスクリプトを実行」を右側へドラッグします
4. シェルは `/bin/bash`、**入力の引き渡し方法は「引数として」に変更**します（「stdinへ」のままだとファイル名が渡らず、動きません）
5. スクリプト欄に次を貼り付けます

```sh
for f in "$@"
do
    case "$f" in
        *.vst3|*.component)
            xattr -dr com.apple.quarantine "$f"
            ;;
    esac
done
```

6. 名前を付けて保存します（例：`VST3検疫解除`）
7. AU（`.component`）も使う場合は、対象フォルダを `~/Library/Audio/Plug-Ins/Components` にした同じフォルダアクションをもう1つ作ります

注意：このフォルダへ入れた `.vst3` / `.component` は、出所を問わず自動で隔離属性が外れます。自分でビルドしたものや、信頼できる入手先のものだけを入れてください。DAW で認識されないときは、上のコマンドを手動で実行してください。

### 5. DAW で確認する

1. Studio One などの DAW を起動します（起動時にスキャンされます）。すでに起動していた場合はプラグインの再スキャンを実行してください
2. エフェクト一覧に **ReviVerb QR**（keiso 製）が表示されれば成功です
3. Room Size と Decay の効き、Freeze の保持と解除、尾に揺れ（ピッチの色付き）がないか、ON/OFF でプチノイズが出ないかを確認してください

## プロジェクト構成

```
.
├── CMakeLists.txt            ビルド設定（JUCE 8.0.10 を自動取得、最低macOS 10.13）
├── LICENSE                   AGPL-3.0 全文
├── SPEC.md                   確定仕様書 v1.2
├── Source/
│   ├── QrReverb.h              リバーブ本体（DSP：無変調タンク＋初期反射＋Freeze）
│   ├── PluginProcessor.h/.cpp  パラメーター／プリセット／入出力処理
│   └── PluginEditor.h/.cpp     画面（720×420、アンバーLCD表示＋ロータリー11個＋Program/Presetメニュー＋FREEZE/ON＋バージョン表示）
├── Test/
│   └── TestMain.cpp            DSPサニティテスト（任意ビルド、製品には含まれません）
└── .github/workflows/
    └── build-mac.yml         GitHub Actions の自動ビルド設定（minos確認ステップ付き）
```

## 修正履歴

### v1.2.0（2026-12-27 ソースのみ・未ビルド）

- 画面デザインを変更しました（720×420、暗いパネル＋アンバーのLCD風Program／Preset表示＋値アーク付きノブ。ReviVerb 480／224と共通のデザイン言語で、QRはアンバーです）
- ノブ配置を信号の流れ順にしました。上段は Pre-Delay → Decay → Room Size → Density → Width、下段は Bass Decay → Damping → Low Cut → High Cut → Mix → Output です（Mix／Outputは右下）
- FREEZE は上段右、A／>／B の左にアンバーランプ付きボタンとして置きました（ONで点灯）
- 音・パラメーター・保存形式は変更していません。既存のDAWプロジェクトやユーザープリセットはそのまま読み込めます

### v1.1.0（2026-12-26 ビルド準備）

- ファクトリープリセットを5種から20種に増やしました（Small Vocal Booth ほか7種＋空間系8種。いずれも独自の値です）
- ユーザープリセットの保存・呼び出し・削除を追加しました（Preset メニュー内、Freeze の状態も保存されます）
- A/B 比較と A から B へのコピー（「>」ボタン）を追加しました
- 表示中のプリセットをもう一度選ぶと、そのプリセットの値に戻るようになりました
- パラメーターを素早く動かしたときの音の濁りを抑える修正（Pre-Delay のクロスフェード化、平滑化の延長、Program 切替時のウェットフェード）
- 成果物名を `ReviVerbQR-macOS` に変更しました

### 製品名の変更（2026-12-03、バージョンは v1.1.0 のまま・ソースのみ）

- シリーズ名を「Retro Verb」から「ReviVerb」に変更（同名に近い既存製品があるため）。本製品も「Retro Verb QR」から **ReviVerb QR** に改名しました
- プラグインコード（RVQR）とバンドル ID は変更していないので、DAW での認識はこれまで通りです
- ユーザープリセットの保存先も `keiso/ReviVerb QR/User Presets` に変更しました（旧フォルダからの移行処理はありません）

### v1.0.0（2026-12-03）初版
