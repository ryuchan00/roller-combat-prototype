# Roller Combat Prototype

ローラー走行する装甲機で市街地の敵機を全滅させる、UE 5.5（C++）製のプロトタイプゲーム。1面のみ。
機体「RC-07 Bulwark」はオリジナルデザイン。

## 取得したあとの準備

街の建材と一部の効果音はEpicのサンプル素材で、再配布できないためこのリポジトリには含めていない。
「作り直す手順」の1で自分の環境に取り込み、`Build.cmd` を実行してから起動する。

## 起動

`Launch.cmd` を実行する。エディタで開く場合は `RollerCombatPrototype.uproject`。
初回はシェーダーのコンパイルで1〜2分固まることがある。

## 操作

Xboxコントローラー（XInput）とキーボード＋マウスに対応。画面左下のガイドは、最後に触った方の表示に切り替わる。

| キーボード | ゲームパッド | 動作 |
|---|---|---|
| WASD / マウス | 左 / 右スティック | 移動 / 照準 |
| Shift | LT | ローラーダッシュ（最高 約83km/h、離すと惰性走行、逆方向入力で急制動） |
| Q / E | LB / RB | ターンピック（短押しで約60度、長押しで最大180度） |
| （自動） | （自動） | 照準の近くに入った敵を自動ロックし、武器がその敵を狙う。視点は自由（橙の枠） |
| Space / ホイール | R3 | ターゲットアシスト。視点が敵を追い続ける（赤い枠）。視点を動かすとその先の敵へ切り替わる / 次の敵へ |
| 左クリック / R | RT / Y | マシンガン（60発）/ リロード |
| 右クリック | B | 肩部ミサイル4連射（追尾、再装填5秒） |
| F | X | アームパンチ。24m以内の敵へ踏み込み、炸薬で前腕を撃ち出す（90〜160ダメージ） |
| 中クリック | A | 望遠（等倍 → 2.5倍 → 5倍） |
| Esc / Enter | Menu / View | ポーズ / やり直し（決着後は Menu でも再出撃） |

## 敵

9機。視界（70m・左右60度）に入る、9m以内に近づく、または被弾すると気づき、35m以内の僚機にも知らせる。
気づくと接近し、横移動しながら断続射撃する。こちらが速いほど敵の弾は散る。見失うと最後に見た場所を探す。

## 調整する場所

- 速度、ピック、ダメージ、散布: `Source/RollerCombatPrototype/CombatRules.h`
- 右スティックの感度と上下反転: `RollerMechMovement.cpp` の先頭（`StickYawDegrees`、`StickPitchDegrees`、`bInvertStickPitch`）
- パッドの振動: 現在オフ。`CombatRules.h` の `bRumbleEnabled` を `true` にすると有効になる
- 武器の間隔: `RollerMechWeapons.cpp` / 敵の知覚と距離: `EnemyMech.cpp` の先頭
- 街と敵の配置: エディタで `Content/Maps/CityCombat` を編集する。`CityBuilding` は種類、幅、階数を変えられる
- 機体モデル: `Art/build_mech.py`（Blender 4.5）。部品は `Content/Mech/SM_Mech_*` で、同名で差し替えられる

## 作り直す手順

1. `python -I Scripts/import_vault_assets.py <VaultCache> <このフォルダ>/Content`（City Sample と ShooterGame が必要）
2. `blender -b -P Art/build_mech.py` と `python Art/build_audio.py`
3. `Build.cmd`

マップを生成し直すと手編集は消える。実行するときだけ `REBUILD_CITY=1` を付けて `Scripts/create_map.py` を動かす。

## 検証

- 単体テスト: `UnrealEditor-Cmd RollerCombatPrototype.uproject -ExecCmds="Automation RunTests RollerCombat; Quit" -unattended -nullrhi`
- 通し確認: 起動引数に `-game -CombatDemo` を付けると自動操縦で最後まで戦い、`Saved/Demo` に画像を残す

## 既知の制限

- Virtual Shadow Maps は起動直後にGPUがハングすることがあったため無効（`Config/DefaultEngine.ini`）
- 敵の移動は簡易な障害物回避で、経路探索はしていない
- パッケージ化（exe単体での配布）は未確認
- 街と一部の効果音はEpicのサンプル素材。UE製プロダクト以外では使えない
