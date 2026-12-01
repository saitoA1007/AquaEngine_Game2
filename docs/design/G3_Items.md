# G3 アイテム(弾+1、CT-)

2026-12-01にユーザーが確定した設計。実装後の見た目・手触りは実機で確かめて調整する。

## 1. 目的

敵を倒すと一定確率でアイテムが落ち、取ると弾を撃つ力が上がる。アセットは新しく作らない。

## 2. 方式

- レベルアップではなくアイテム。撃破で一定確率で落ち、触れると取れる。
- ゲームは止めない。選択画面はない。

## 3. 落ち方

- 撃破のたびに`dropChance`の確率で1個落とす。乱数は`std::mt19937`でシード固定。
- 撃破の位置(XZ)に置く。
- フィールドに同時に置ける数は`maxItemsOnField`まで。超える分は落とさない。事前確保の枠はコードの定数(`ItemView::kSlotCount`=32)で、`maxItemsOnField`はそれ以下に抑える。
- 種類は、まだ上限に達していない種類から等確率で選ぶ。両方とも上限なら落とさない。

## 4. 効果

そのプレイの終わりまで続く。シーンを作り直すとリセットする。

| アイテム | 効果 | 上限・下限 |
| --- | --- | --- |
| 弾+1 | 1回に撃つ弾の数を1増やす | 上限`maxShotCount` |
| CT- | クールタイムを`cooldownStep`ずつ減らす | 下限`minCooldownTime` |

- 保存済みの`cooldownTime`と`shotCount`は基準のまま書き換えない。取った個数を別に持ち、使うときに「基準+個数」を上限・下限で抑えた値を使う。
- 定数`Player::kMaxShotCount`(32)は安全のための上限として残す。
- 上限・下限に達した後に、落ちていた同じ種類を拾っても効果はない(アイテムは消える)。
- 弾の扇形の作り方は変えない。

## 5. 取り方と寿命

- 自機との距離が「自機の半径+`pickupRadius`」以内で取る(XZの距離。コライダーは使わない)。
- `attractRadius`以内に入ったら、`attractSpeed`の速さで自機へ寄る。
- `lifeTime`で消える。最後の`blinkTime`は点滅する(`blinkInterval`ごとに描く・描かないを切り替える)。
- 時間はゲームの時間(ゲームオーバー中は止まる)。

## 6. 見た目

- 主役は文字「弾+1」「CT-」。`OutlinedText`とHIT表示と同じフォント(`源直ゴシック EMG 2 - Medium`)を使い、`ComboPopupView::WorldToScreen`と同じ方法でワールドの位置から画面の位置を求めて描く。
- 文字の足元に、`hpCore`(正八面体)を小さく、種類ごとの色でゆっくり回して置く。
- 点滅は、文字と正八面体を一緒に描く・描かないで表す。

## 7. 構成

| ファイル | 役割 |
| --- | --- |
| `Application/Game/Item/ItemManager` | `IGameObject`。落とす、寿命、吸い寄せ、取る判定、`Player`への通知、調整値の登録 |
| `Application/Game/Item/ItemView` | 見た目だけ(正八面体と文字)。`ItemManager`が所有する |
| `Application/Game/Player/Player` | 取った個数を受け取る関数、上限・下限と1個あたりの量の調整値、上限に達したかを返す関数 |
| `Application/Scene/GameScene` | `ItemManager`をプレイヤーと敵の後に作る。撃破の通知で「落とす」を呼ぶ |

## 8. 調整値

初期値の「仮」は、実装時に仮で決めた値。

| グループ | 名前 | 初期値 | 内容 |
| --- | --- | --- | --- |
| `Player/Item` | `maxShotCount` | 8 | 弾数の上限 |
| `Player/Item` | `cooldownStep` | 0.02 | 「CT-」1個で減る秒数 |
| `Player/Item` | `minCooldownTime` | 0.05 | クールタイムの下限(秒) |
| `ItemManager/Drop` | `dropChance` | 0.05 | 撃破1回で落とす確率 |
| `ItemManager/Drop` | `maxItemsOnField` | 10 | 同時に置ける数 |
| `ItemManager/Drop` | `lifeTime` | 8.0 | 消えるまでの秒数 |
| `ItemManager/Drop` | `blinkTime` | 2.0 | 点滅する秒数 |
| `ItemManager/Drop` | `blinkInterval` | 0.15(仮) | 点滅の間隔(秒) |
| `ItemManager/Pickup` | `pickupRadius` | 0.6(仮) | 自機の半径に足す、取る距離 |
| `ItemManager/Pickup` | `attractRadius` | 3.0(仮) | 寄り始める距離 |
| `ItemManager/Pickup` | `attractSpeed` | 12.0(仮) | 寄る速さ |
| `ItemView/Gem` | `gemScale` | 0.35(仮) | 正八面体の大きさ |
| `ItemView/Gem` | `gemHeight` | 0.5(仮) | 正八面体の高さ |
| `ItemView/Gem` | `gemSpinSpeed` | 1.5(仮) | 回る速さ(ラジアン/秒) |
| `ItemView/Gem` | `shotCountColor` | 白に近い水色(0.95, 0.97, 1.0, 1.0)(仮) | 弾+1の色 |
| `ItemView/Gem` | `cooldownColor` | 濃い水色(0.3, 0.6, 0.9, 1.0)(仮) | CT-の色 |
| `ItemView/Text` | `textSize` | 30(仮) | 文字の大きさ(px) |
| `ItemView/Text` | `textHeight` | 1.1(仮) | 文字の下端の高さ(ワールド座標) |
| `ItemView/Text` | `textColor` | 白 | 文字の色 |
| `ItemView/Text` | `textOutlineColor` | 暗い紺 | 縁の色 |
