# モジュールの手動更新

起動時の通信はありません。選択中のモジュールに対して「更新確認」（R）を押すと、同じフォルダの update.url にある HTTPS URL から更新情報を取得します。新しい版があればバージョン、日付、容量、配布先、更新内容を確認できます。「更新する」（A）で取得し、B で戻ります。

## 配布する人

1. tools/pack_modules.py の version を上げ、Build-Modules.bat でビルドします。版番号は 0.1.1 のような数字3組です。
2. SEHmodule_InazumaElevenGO2 フォルダで次の例の URL を実際の配布先に置き換えて実行します。最初が固定の JSON URL、次が今回の ZIP URL です。

```powershell
python -B tools/release.py "https://example.org/module.json" "https://example.org/neppuu.zip" --notes "装備編集を改善"
```

3. dist/release/SaveEditHub-Neppuu/ 内の neppuu.zip を先に、module.json を後に公開します。ツールによる自動公開はありません。生成した無圧縮 ZIP をそのまま使用してください。上限は16 MiBです。更新内容は改行、半角二重引用符、バックスラッシュを含まない180バイト以内の短文です。
4. 最初の引数に指定した module.json の HTTPS 直リンクをそのままQRコードにしてください。ZIPのURLやJSON本文は入れません。
5. ハブで X を押して読み取り、URLを確認して A、配布情報を確認して A で導入します。未導入なら新規インストール、旧版なら更新します。0.1.0 に update.url がなくてもQRから更新できます。以後は R で手動確認できます。同じ版や古い版は上書きしません。

手動で導入する場合はこの ZIP を SD ルートに展開します。既存の利用者は同じ配布先の update.url だけを SD の 3ds/SaveEditHub/modules/neppuu/ に追加できます。

ログインや確認画面のない HTTPS 直リンクが必要です。別ドメインも指定できます。リダイレクトは絶対 HTTPS URL に限ります。3DS の HTTP サービスで接続できない配布先もあります。

## 注意

CRC32 は破損検出用です。署名検証はありません。信頼できる配布元を使ってください。更新時はモジュールフォルダ全体を交換します。独自ファイルは入れないでください。ハブの設定、お気に入り、テンプレート、セーブのバックアップはフォルダ外にあります。

交換中は電源を切らないでください。復元失敗と表示された場合は SD を PC で確認し、modules/neppuu が存在しない場合に限り modules/.old-neppuu を neppuu に戻してください。.new-neppuu は作業用です。前回の作業フォルダが残っているときは退避してから再試行してください。
