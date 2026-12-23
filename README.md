# ルーン シリーズ 日本語化プロジェクト

ルーン（Rune）シリーズを日本語で遊べるようにする、非公式のファンメイド日本語化プロジェクトです。
Steam で販売されていた PC 版を対象にしています。
開発元・販売元とは関係ありません。

- サイト（作品の紹介・入れ方）: https://higesho.github.io/rune-ja/
- ダウンロード: [リリース](https://github.com/higesho/rune-ja/releases)

## 作品一覧

| 作品 | 状態 | ダウンロード |
|---|---|---|
| ルーン クラシック（Rune Classic） | 公開中 | [RuneClassic_JP.zip](https://github.com/higesho/rune-ja/releases/tag/runeclassic-v1.0) |

入れ方と外し方は、サイトをご覧ください。
パッチは、ゲームのファイルを書き換えません。配布物には原作のプログラムやデータは入っていません。

## ソース

`src/` は日本語化 DLL（ゲームの `System` フォルダに置く `wsock32.dll`）のソースです。
Visual Studio 2022 の `build.bat` でビルドします。訳文と字のデータ（`build/patch.bin`）は、リリースの zip の DLL にだけ入っています。

DLL はゲームの中の位置を固定値で持たず、起動時に関数の名前と命令の並びを探して決めます。

## ご意見・誤訳の報告

誤訳や不自然な訳に気づいたら、Issues で教えてください。

## クレジット・権利

- Rune は Human Head Studios ほかの作品です。ゲームの画像・文章の権利は原作の権利者にあります。
- 日本語の文字は、BIZ UDゴシックと Noto Serif JP（どちらも SIL Open Font License 1.1）です。
- フックには MinHook（BSD 2-Clause License）を使っています。
