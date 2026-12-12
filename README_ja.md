# Scheme CD music/sound ripper

Scheme CD Ripperは、オーディオCDをFLAC形式にリッピングするLinux用コマンドラインツールです。

![cdrip](./images/cdrip_120.png)

[![Project Status: Active – The project has reached a stable, usable state and is being actively developed.](https://www.repostatus.org/badges/latest/active.svg)](https://www.repostatus.org/#active)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)

配布パッケージ一覧(Debian/Ubuntu): https://github.com/kekyo/scheme-cd-ripper/releases

----

[(English language is here)](https://github.com/kekyo/scheme-cd-ripper)

## これは何？

Scheme CD Ripperは、オーディオCDをFLAC形式でリッピングするLinux用コマンドラインツールです。
複数のCDDBサーバーから自動的にメタデータを取得し、FLACファイルにタグを挿入します。

このワークフローは、大量のCDを連続的に処理し、アーカイブ用途に活用することを目的として設計されています。

### 機能

- 音楽ストリームの完全性チェック（`cd-paranoia`を使用）を実行しながら、オーディオトラックをFLAC形式でエンコード・保存します。
- ディスクのTOCを読み取り、複数のCDDBサーバーとMusicBrainzに照会します。一致した情報をすべて統合し、候補を選択することができます。更に、柔軟なメタデータ自動検索機能と候補の正規表現フィルタで、自動タグ付けの負担を軽減。
- Vorbis comments（FLAC形式のID3タグに相当）を自動挿入。さらにDiscogsやCAAにカバーアート画像が存在する場合、自動埋め込みが可能。
- 指定したタグによる書式でファイル名とディレクトリを自動生成。
- ファイル出力にGNOME GIO（GVfs）を使用するため、URL経由でNASなどのデバイスへ直接出力可能。
- 複数CDの効率的な処理のための連続モードをサポート。

![Example session](./images/session.png)

-----

## インストール

Debian (trixie, bookworm) / Ubuntu (24.04, 22.04) では、[ビルド済みバイナリがここにあります](https://github.com/kekyo/scheme-cd-ripper/releases)。
パッケージは環境ごとに2種類 (`cdrip.deb`, `libcdrip-dev.deb`) がありますが、`cdrip`コマンドを使うだけなら前者のみインストールすればOKです。
後者はこの機能を使いたい場合の、C言語向けAPIライブラリです。

上記以外の環境の場合は、自分でビルドすることも可能です。その場合は [Self Building](https://github.com/kekyo/scheme-cd-ripper#self-building) を参照してください。

## コマンドの使用方法

単に `cdrip` コマンドを実行すれば、あなたのPCのCDドライブを検出して動作を始めます。
リッピングしたFLACファイルは、カレントディレクトリ配下にアルバム名のサブディレクトリを作り、その下に格納されます:

```bash
cdrip
```

デフォルトのオプションはcdripを簡単に使用できるように設定されています。
もちろん、以下のように好みに合わせて調整することも可能です:

```bash
cdrip -d /dev/sr1 -f "{artist:n/title:n}.flac" -r
```

以下にオプションを示します:

- `-d`, `--device`: CDデバイスのパス（`/dev/cdrom` など）。指定しない場合、利用可能なCDデバイスを自動検出して一覧表示します。
- `-f`, `--format`: FLAC出力ファイルパスの形式。`{}`内のタグ名を使用し、タグは大文字小文字を区別しません（後述）。
- `-m`, `--mode`: 整合性チェックモード: `best`（完全な整合性チェック。デフォルト）または `fast` (チェックを無効化)
- `-c`, `--compression`: FLAC圧縮レベル (デフォルト: `auto` (best --> `5`, fast --> `1`))
- `-w`, `--max-width`: カバーアートの最大幅（ピクセル、デフォルト: `512`）
- `-s`, `--sort`: CDDB検索結果をアルバム名順に並べ替えて表示。
- `-ft`, `--filter-title`: CDDB候補のタイトルを正規表現でフィルタ（大文字小文字無視、UTF-8）
- `-nr`, `--no-recrawl`: CDDBのタイトル候補でMusicBrainzを再検索しない
- `-r`, `--repeat`: 終了後に次のCDのリッピング作業を連続して行う。
- `-ne`, `--no-eject`: リッピング終了後もCDをドライブ内に保持する。
- `-a`, `--auto`: 完全自動モードを有効化（プロンプトなし）。
  メディアが挿入されている最初のドライブを選択し、CDDBの先頭エントリを選び、リピートモードではプロンプトなしでループする。
- `-ss`, `--speed-slow`: リッピング開始時にドライブの読込速度を等速(1x)へ要求する（デフォルト）。
- `-sf`, `--speed-fast`: リッピング開始時にドライブの読込速度を最大へ要求する。
- `-g`, `--replaygain`: ReplayGain タグ付与を有効化する（デフォルト）。
- `-ng`, `--no-replaygain`: ReplayGain タグ付与を無効化し、従来どおりトラック単位で即時保存する。
- `-pl`, `--playlist`: CD のリッピングが成功した後、リッピングしたファイルを含むディレクトリに相対パスの M3U プレイリスト（`<album>.m3u`）を作成する（デフォルト）。
- `-npl`, `--no-playlist`: M3U プレイリストを作成しない。
- `-dc`, `--discogs`: Discogsのカバーアートの使用方法（`no`,`always`,`fallback`、デフォルト: `always`）。
  対話モードでは、DiscogsとCAAの両方が候補になったときのデフォルト選択にも使われます。
- `-v`, `--cover-art <mode>`: 端末でのカバー表示を`auto`、`kitty`、`ascii`、`none`から選ぶ。既定値は`auto`。
- `-nv`, `--no-cover-art`: カバーアートの端末表示を無効化する。`-v none`と同じ。
- `-ro`, `--read-offset <num>`: 左右1組のサンプル単位で読み取り位置を補正する。
- `-na`, `--no-accurate`: 既定で有効なAccurateRip照合を無効化する。
- `--measure-offset [tracks]`: 挿入中のCDを使って読み取りオフセットを測定する。トラック数省略時は3。
- `-l`, `--logs`: デバッグログを出力する。
- `--permissions <ugo>`: 出力パーミッションを`664`のような3桁8進数で指定する。`--update`では無視。
- `--permission-warnings`, `--no-permission-warnings`: 出力パーミッション補正失敗時のwarning表示を切り替える。`--update`では無視。
- `--tag`, `--tags <key=value>`: 通常リッピング時にVorbis commentタグを上書きする。複数指定可、`--update`では無視。
- `-i`, `--input`: cdrip設定ファイルのパス（デフォルト検索: `./cdrip.conf` --> `~/.cdrip.conf`）
- `-u`, `--update <file|dir> [more ...]`: 埋め込みタグを使用してCDDBから既存のFLACタグを更新（他のオプションは無視）

同じ設定をCLIで複数回指定した場合は後の値を採用します。例えば`-nv -v kitty`ではKitty表示が有効です。
`mode=fast`はドライブ読み取り時の検査方法を選び、AccurateRip照合とは独立しています。

対応する設定項目を持つコマンドラインオプション（`-u` および `-i` を除く）は、`-i` で指定された設定ファイルの内容を上書きできます。

ReplayGain が有効な場合、すべてのトラックは一度テンポラリディレクトリへリッピングされます。最終保存先に `.flac` が現れるのは、アルバム全体のリッピング完了後に ReplayGain タグを書き込んでからです。

TIPS: MusicBrainzタグ付けで大量のCDを連続してインポートしたい場合は、`cdrip -a -r` オプションを指定することで実現できます。また、同じシリーズのCDをリッピングする場合は、 `-ft` オプションでタイトルをある程度絞り込んでおけば、CDDB候補の選択ミスを減らすことができます。

TIPS: いくつかのハードウェアメディアプレーヤーでは、圧縮レベルを6以上にすると誤動作を起こします。したがって、Scheme CD ripperのデフォルトは5となっています。

## CDDBタグの挿入

CDDBサーバー、またはMusicBrainzから楽曲の情報を自動的に取得して、トラック名を自動的に適用したり、
FLACのVorbis comments（FLACにおけるID3タグのようなもの）を追加したりすることができます。

また、複数のCDDBサーバーから得られた情報をマージすることもできます。複数の候補から一つまたはそれ以上の候補をカンマかスペースで区切って指定してください。
最初に指定された候補の番号が最も優先され、以降に続きます。ジャンルタグ（`genre`）は自動的に結合されます。

以下の例では、3と12の候補を順に適用します:

```bash
Fetcing from CDDB servers ...

[1] BarlowGirl - For the Beauty of the Earth (Studio Series) (via freedb (japan))
[2] Bomani "D'mite" Armah - Read a Book Single (via freedb (japan))
[3] Stellar Kart - Angel In Chorus (Studio Series) (via freedb (japan))
[4] Disney - Shanna (via dbpoweramp)
[5] Ladina - Verbotene Liebe (via dbpoweramp)
[6] Across The Sky - Found By You [Studio Series]  (2003) (via dbpoweramp)
[7] Bomani "D'mite" Armah - Read a Book Single (via dbpoweramp)
[8] Cuba Libre - Sierra Madre (via dbpoweramp)
[9] Big Daddy Weave - You're Worthy Of My Praise(Studio Series) (via dbpoweramp)
[10] BarlowGirl - For the Beauty of the Earth (Studio Series) (via dbpoweramp)
[11] Crossroads - Unknown (via dbpoweramp)
[12] Stellar Kart - Angel In Chorus (Studio Series) (via dbpoweramp)
[13] Tigertown - Wandering Eyes EP (via dbpoweramp)
[14] Jerry Smith - Twinkle Tracks (via dbpoweramp)
[15] DONALDO 22 - DONALDO22 (via dbpoweramp)
[0] (Ignore all, not use these tags)

Select match [0-15] (comma/space separated, default 1): 3,12
```

以下に挿入されるVorbis commentsを示します:

|キー名|内容|情報元|
|:----|:----|:----|
|`title`|音楽タイトル|CDDB,MusicBrainz|
|`artist`|アーティスト名|CDDB,MusicBrainz|
|`album`|アルバム名|CDDB,MusicBrainz|
|`genre`|ジャンル|CDDB,MusicBrainz|
|`date`|日付（決められていないフォーマット）|CDDB,MusicBrainz|
|`year`|`date`から派生するファイル名フォーマット専用の年|internal|
|`tracknumber`|トラック番号|internal|
|`tracktotal`|CD辺りのトラック数|internal|
|`albumartist`|アルバムアーティスト|MusicBrainz|
|`discnumber`|リリースパッケージ内のCD番号|MusicBrainz|
|`disctotal`|リリースパッケージのCD枚数|MusicBrainz|
|`media`|メディアフォーマット|MusicBrainz|
|`medium`|メディアタイトル（`musicbrainz_mediumtitle`の別名）|MusicBrainz|
|`releasecountry`|リリース国|MusicBrainz|
|`releasestatus`|リリース状況|MusicBrainz|
|`label`|ラベル名|MusicBrainz|
|`catalognumber`|カタログ番号|MusicBrainz|
|`isrc`|ISRC|MusicBrainz|
|`cddb`|取得したCDDBサーバー名|internal|
|`cddb_date`|CDDB情報を取得した日時（ISOフォーマット）|internal|
|`cddb_discid`|CDDBディスクID（CDDBサーバーから情報を再取得する際に必要）|internal|
|`cddb_offsets`|各トラックの開始オフセットリスト（CDDBサーバーから情報を再取得する際に必要）|internal|
|`cddb_total_seconds`|CD全体の時間（CDDBサーバーから情報を再取得する際に必要）|internal|
|`musicbrainz_release`|リリースMBID（MusicBrainzのリリース特定ID）|MusicBrainz|
|`musicbrainz_medium`|メディアMBID（MusicBrainzのメディア特定ID）|MusicBrainz|
|`musicbrainz_mediumtitle`|メディアタイトル（複数メディア時のみ、空の場合はVorbis commentにのみ`CD n`を挿入）|MusicBrainz|
|`musicbrainz_mediumtitle_raw`|メディアタイトル（raw、フォーマット専用。単一メディアでも使用可）|MusicBrainz|
|`musicbrainz_releasegroupid`|リリースグループMBID|MusicBrainz|
|`musicbrainz_trackid`|トラックMBID|MusicBrainz|
|`musicbrainz_recordingid`|レコーディングMBID|MusicBrainz|
|`musicbrainz_discid`|MusicBrainzディスクID（MusicBrainzからの情報取得に成功したら削除）|internal|
|`musicbrainz_leadout`|MusicBrainz CDリードアウト時間（MusicBrainzからの情報取得に成功したら削除）|internal|
|`discogs_release`|DiscogsリリースID（数値）|MusicBrainz|
|`replaygain_track_gain`|ReplayGain トラックゲイン|internal|
|`replaygain_track_peak`|ReplayGain トラックピーク|internal|
|`replaygain_album_gain`|ReplayGain アルバムゲイン|internal|
|`replaygain_album_peak`|ReplayGain アルバムピーク|internal|

CDDBやMusicBrainzから情報を得る場合、これらのすべてのタグ情報が得られるとは限りません。

Note: 心配する必要はありません。Vorbisコメントは通常大文字で記述されますが、この文書では単に小文字を使用しています。

### 手動タグ上書き

CDDB/MusicBrainzの候補選択とマージ後にタグを上書きするには、`--tag key=value`（または`--tags key=value`）を使用します:

```bash
cdrip --tag artist="The Billy Bob Trio" --tag albumartist="The Billy Bob Trio"
```

キーは大文字小文字を区別せず、このオプションは複数回指定できます。
上書きはファイル名フォーマットと埋め込みVorbis commentの両方に反映されます。
repeat/autoモードを含むコマンド実行全体に適用されるため、無関係なCDを続けて処理する場合は指定しないでください。
空キーや空値はエラーになります。
`--tag`は`--update`指定時には無視されます。

### 出力パーミッション

デフォルトでは、通常のファイル作成で得られるはずの権限へ最終出力を補正します:

- ファイル: `0666 & ~umask`
- 最終親ディレクトリ: `0777 & ~umask`

この値を上書きするには、`--permissions 664` または `[cdrip] permissions=664` を指定します。
値は`000`から`777`までの3桁8進数だけを受け付けます。
明示指定時、ファイルは指定値そのままになり、ディレクトリはu/g/o各桁に何らかのbitが立っていれば実行bitを追加します。
例えば`664`はファイル`0664`、ディレクトリ`0775`になります。

`smb://...`などのGIO URI出力では、GIO属性による設定を試行し、非対応の場合はwarningのみを出します。
これらのパーミッション補正warningだけを非表示にするには、`[cdrip] permission_warnings=false`または`--no-permission-warnings`を指定します。
`--permissions`は`--update`指定時には無視されます。

## MusicBrainzとタグについて

- [MusicBrainz](https://musicbrainz.org/) は、構造化されたID、クレジット、ジャンル、リリースメタデータを提供するコミュニティ管理の音楽データベースです。
- CDDBサーバーは主にトラックタイトルなどのテキストフィールドを返しますが、MusicBrainzは正確なリリースレベルのメタデータと安定したIDを返すため、タグ付けの精度が向上します。
- Scheme CD ripperでは、`[cddb]`セクションの`servers`リストに`musicbrainz`を追加するだけで有効化できます。デフォルトのサーバーリストには既に含まれています。

CDDBの候補は、曲数と各曲の長さを手元のCDと照合します。長さを確認できなかった候補には選択画面で`unverified track lengths`と表示します。こうした候補を使う場合は番号を指定してください。自動選択とMusicBrainzのタイトル再検索には、照合できた候補を使います。

MusicBrainzのタイトル再検索で使うのは、アルバム名と取り込むディスク1枚の曲数です。CDDBの候補からアーティスト名を特定できる場合は、最初の検索にその名前も加えます。一致する盤が見つからなければ、アーティスト名の条件を外して検索します。

### カバーアートの埋め込み

MusicBrainzから情報を取得した場合は、追加でカバーアート画像の取得を試みます。
プレイヤーがカバーアートの表示機能を持っていれば、カバーアート画像が表示されます:

![Cover art](./images/aa.png)

- カバーアートは MusicBrainz/CAA または Discogs から埋め込めます。CDDBサーバー自体は画像を提供しませんが、MusicBrainzがマッチしないCDDBのみの候補でも、Discogsのタイトル検索を利用できます。
- 通常の対話モードでは、Cover Art Archive と Discogs の両方の画像が取得できた場合、両方の候補を表示して `1` または `2` で選択できます。
  TTY 上で ANSI/ASCII アート表示が有効な場合は、2つのプレビューが左右のカラムで並んで表示されます。
  デフォルト選択は `-dc`/`--discogs` に従い、`always` は Discogs、`fallback` と `no` は Cover Art Archive が既定になります。

  ![Cover art selection](./images/aa-2.png)

- カバーアートは常にPNGフォーマットに再変換されます。
  これは、CAAから提供される画像フォーマットに特殊なメタデータ（ICCプロファイルなど）が含まれている場合があり、これがハードウェアメディアプレーヤーで画像を表示できないことに繋がります。
  PNGフォーマットなので、画像が老化することはありません（取り除かれるICCプロファイルでsRGBへの色空間変換が行われるので、その意味での「老化」はあります）。
- Discogsのカバーアートは、MusicBrainz release から `discogs_release` タグが得られる場合はそのIDを優先します。このタグが無い場合は、MusicBrainz以外のCDDB候補の `ARTIST` と `ALBUM` でDiscogsを検索し、CD形式・アルバム名・アーティスト名・トラック数・十分なトラック名一致を満たす保守的な候補だけを使用します。
- Discogsのタイトル検索で3件以上の画像候補が残る場合、対話モードでは上位2件だけを提示します。リピートモードおよび完全自動モードでは最上位候補を使用します。
- `-dc`/`--discogs` で優先順を指定できます: `always`（デフォルト: Discogsを優先し失敗時にCAA）、`fallback`（CAA優先で失敗時にDiscogs）、`no`（Discogsを使用しない）。
- Discogsのデータと画像はDiscogs API経由で取得します。Discogs API Terms of Use: https://support.discogs.com/hc/en-us/articles/360009334593-API-Terms-of-Use

### 端末でのカバーアート表示

`--cover-art auto|kitty|ascii|none`で表示方式を選べます。初期値は`auto`です。`auto`では、`TERM=xterm-kitty`なら問い合わせを行わずKitty画像表示を使います。それ以外の端末では、初回のプレビュー時にKitty方式への対応を問い合わせます。対応を確認できればKitty方式、未対応や応答待ちの期限切れの場合はANSI/ASCII表示です。判定結果は、その実行中のプレビューで再利用します。

`kitty`はKitty方式、`ascii`はANSI/ASCII表示、`none`は非表示です。標準入力がリダイレクトされているなど、表示先の端末から応答を読めない場合は問い合わせを行いません。Kitty方式に対応しているのに自動検出できない端末では、`--cover-art kitty`を指定できます。`TERM`を変更する必要はありません。
プレビューを生成できない場合は、理由を標準エラーへ表示します。候補画像を表示できなくても、番号によるカバーアートの選択は続けられます。

tmuxやscreen経由ではANSI/ASCII表示に戻ります。標準出力をファイルへリダイレクトした場合は画像を表示しません。`--no-cover-art`（`-nv`）は、方式にかかわらず端末表示を無効にします。画像の取得とFLACへの埋め込みには影響しません。

以下は [elder-terms](https://github.com/kekyo/elder-terms/) を使用して scheme-cd-ripper を実行した例です:

Kittyでのカバーアート例 (`--cover-art auto`):

![Kitty cover art](./images/aa3-kitty.png)

ASCIIでのカバーアート例 (`--cover-art ascii`):

![ASCII cover art](./images/aa3-ascii.png)

### 読み取りオフセットとAccurateRip照合

ドライブの読み取り位置のずれは`--read-offset`で補正できます。値の単位は左右1組のサンプルで、正の値は後方の音声を読みます。CLIで指定しなければ、設定ファイルの`[read_offset]`から使用するデバイスの値を選びます。一致する設定がなければ0です。明示的な`-ro 0`も設定ファイルより優先します。

リップ開始時には、使用するデバイスと対応する`/dev/disk/by-id/`の固有パスを表示します。固有パスがない場合は`(unavailable)`と表示し、処理を続けます。
設定には直接のデバイス名のほか、表示された固有パスを使えます。シンボリックリンクを解決して照合するため、同じ機器を指す複数の設定に異なる値がある場合はエラーになります。

例えば、補正値が+6のドライブでは次のように指定します。

```bash
cdrip -ro 6 --no-eject
```

設定ファイルには、例えば次のように記述します。機器に適した値とパスへ置き換えてください。

```ini
[read_offset]
/dev/disk/by-id/usb-VENDOR_MODEL_SERIAL-0:0=6
```

補正しても各トラックの長さは変わりません。隣接する音声トラックから必要な分を読み足し、ディスク端やデータトラックとの境界を越える部分は無音で埋めます。補正値と無音で埋めたサンプル数は、FLACの`READ_OFFSET`と`READ_OFFSET_PADDED_SAMPLES`タグに記録します。ReplayGainとAccurateRipにも補正後の音声を使用します。

AccurateRip照合は既定で有効です。`--no-accurate`（`-na`）または`[cdrip] accuraterip=false`で無効化できます。読み取りオフセットの補正は、照合を無効にしても適用されます。

`Looking up AccurateRip...`の次の行に`AccurateRip: found 2 records for 12 tracks`とあれば、12曲のCDに照合用のデータが2件登録されているという意味です。CDが未登録の場合や照会に失敗した場合は、同じ行にその理由を表示します。

リッピング中に計算したv1/v2チェックサムをAccurateRipデータベースと比較します。通常の音楽CDが対象で、データトラックを含むCDは未対応です。トラックごとに次の結果を表示します。

| 表示 | 意味 |
|---|---|
| `match` | データベースの値と一致。照合方式と登録件数を表すconfidenceも表示します。 |
| `mismatch` | 登録はありますが、今回の音声と一致する値がありません。 |
| `not in database` | CDが未登録です。 |
| `network error` | 通信に失敗しました。 |
| `invalid database response` | 応答が不正で照合できませんでした。 |
| `unsupported disc layout` | 未対応のディスク構成です。 |

照合結果によってFLACを削除したり、終了コードを変更したりはしません。一致しなかった場合も保存されるため、表示された結果を確認してください。`best`モードはドライブの読み取りを検査する設定で、AccurateRip照合とは別に指定できます。

## ファイル名のフォーマット

ファイル名フォーマットは、ディレクトリ名を含むあらゆるパス用のテンプレートであり、中括弧を用いてVorbis commentsのキー名から自動的に柔軟にパスを決定できます。

デフォルトは `"{album:n/medium:n/tracknumber:02d}_{title:n}.flac"` となっていて、アルバムとメディアタイトルでディレクトリが作られ、その中に `"01_foobar.flac"` のようなファイル名で保存されます。

以下にこのフォーマットの詳細を示します:

- 括弧 `{}` 内で、 `/` や `+` で複数キーを連結し、任意のパスやラベルを結合できます。
  - `/` でパス区切り、 `+` でスペースで結合します。例えば、 `"{album/medium/title}.flac"` と指定すると、アルバムタイトルとメディアタイトルがパス区切りで区切られ、 `"foobar/baz/intro.flac"` のようにサブディレクトリ内にファイルを配置できます。
  - 例: `"{album/medium}"` --> `"Album/Disc1"`
  - 例: `"{album+medium}"` --> `"Album Disc1"`
  - `"{album}/{medium}/{title}.flac"` のように括弧外で区切る場合、`album`や`medium`キーが存在しないと、パスがエラーとなります。しかし、括弧内で区切れば、キーが存在しない場合はパス区切りも追加されません（`+`によるスペース区切りも同様）。
- 文字列は、`:n`という書式指定で安全なパス名に変換できます。
  - パスとして不適切な文字をアンダースコアに置き換え、改行などが含まれる場合は、そこまでの文字列として区切ります。
  - 例: `"{title:n}.flac"`
- 数値は、 `:02d` のような書式指定で先頭ゼロを補間できます。
  - これはC言語の`printf`書式指定と似ていますが、サポートしている指定はこの形式のみです。
  - 例: `"{tracknumber:02d}.flac"` --> `"04.flac"`
- `year`キーは、ファイル名フォーマット専用として`date`から派生します。
  `date`をASCII英数字の連続要素に分割し、1900から2100の範囲にある4桁の要素が1つだけ存在する場合に、その値を使用します。
  候補が無い場合や複数ある場合、`{year}`は`date`にフォールバックします。
  `1999/2000`のように`date`にパス区切りが含まれる可能性がある場合は、`{year:n}`を使用してください。

その他に、以下のような機能があります:

- フォーマット後にディレクトリパスが含まれる場合は、そのディレクトリ群は自動的に作成されます。
- `.flac` 拡張子は省略すると自動的に付加されます。
- Scheme CD ripperはGNOME GIOをサポートしているため、リモートホストへの直接保存用URLを指定することも可能です（GVfsの設定が必要です）。
  - 例: `"smb://nas.yourhome.localdomain/smbshare/music/{title:n}.flac"`

### 既存のFLACファイルを埋め込まれたCDDBタグを使用して更新する

`-u`/`--update` オプションを使用すると、元のCDなしでリッピングしたFLACファイルのメタデータを更新できます:

```bash
# 単一のFLACファイル
cdrip -u album/01_track.flac

# 複数のパス（ファイルまたはディレクトリ。ディレクトリは再帰的に検索され、*.flac ファイルが検出されます）
cdrip -u album1 album2/track03.flac /path/to/archive
```

再取得を行うには、FLACファイルに以下のタグが含まれている必要があります（Scheme CD ripperでリッピングするとこれらのタグが自動的に挿入されます）:

- CDDBサーバーから再取得: `cddb_discid`,`cddb_offsets`, `cddb_total_seconds`
- MusicBrainzからの再取得（初回時）: `musicbrainz_discid`, `cddb_offsets`, `musicbrainz_leadout`
- MusicBrainzからの再取得（初回以外）: `musicbrainz_release`, `musicbrainz_medium`

CDDB候補の取得はリッピング時と同様の方法で行われます。希望する一致を対話的に選択する必要があります（自動モードを除く）。
update modeでは`--tag`による上書き、`--permissions`、permission warningオプションは無視されます。

### CDを使ったオフセット測定

`--measure-offset`は、AccurateRipのドライブ一覧から取得した候補値を、挿入中のCDの登録データと照合します。対象はAccurateRipに登録された通常の音楽CDです。
先頭から指定数のトラックを最後まで読み、1枚分の測定結果を表示して終了します。個数を省略すると3トラック、指定数より曲数が少ないCDでは全トラックを調べます。

```sh
cdrip --measure-offset
cdrip --measure-offset 5 -d /dev/sr0
```

掲載値がない場合や、掲載値で全測定トラックが同じ登録レコードに一致しない場合は、読み取り済みの音声をずらして候補を探索します。
探索範囲は左右1組のサンプル単位で−2940～+2940です。この範囲外の掲載値も、その値での照合は行います。
CDの端で必要な音声を取得できない候補は照合せず、実際に調べた範囲をトラックごとに表示します。

測定結果には、デバイス固有パス、CD識別子、掲載値、候補値、トラックごとの照合方式（v1/v2）と登録件数を表示します。
`record`はCDの登録レコードを区別する番号です。複数トラックの一致は、同じ補正値で同じレコードに一致した場合に表示します。
無音などで複数の候補が一致した場合は、その候補を併記します。候補がない場合は探索範囲内での不一致であり、補正値0の確認結果ではありません。
CD未登録、通信失敗、読み取りエラー、必要な音声の不足は、それぞれ理由を表示します。

測定した全トラックが同じ登録レコードに一致し、その補正値が1つに絞れた場合は、最後に`cdrip.conf`の`[read_offset]`に追加できる設定例を表示します。設定例のキーはドライブの`/dev/disk/by-id/`の固有パスです。設定に使える固有パスがないときは、`/dev/sr0`などのデバイスパスを使います。

測定ではFLACの保存、カバー画像取得、ReplayGain処理、ディスクの排出を行わず、通常リップの`repeat`設定も適用しません。
通常リップ用の`accuraterip=false`でも測定は可能です。`--no-accurate`、`--read-offset`、`--update`との同時指定はエラーになります。
読み取り速度や検査モードには、通常の`--speed-fast`や`--mode`などを使えます。

同じ曲でもCDの製造版によって音声の位置が異なる場合があります。1枚の結果だけでは、ドライブと製造版によるずれを区別できないことがあります。
詳しくは[AccurateRipの説明](https://www.accuraterip.com/keydiscs.htm)を参照してください。
手元の複数のプレスCDで結果を比較し、採用する値を設定ファイルへ転記してください。`[read_offset]`がすでにある場合は、そのセクションで対象ドライブの行を追加または更新します。

## 設定ファイルフォーマット

Scheme CD ripperは設定ファイルを参照します。INI形式に似た形式です。

`cdrip.conf` (現在のディレクトリ) --> `~/.cdrip.conf`: この順序で最初に発見されたファイルが読み込まれます。
`-i`/`--input` オプションを使用してファイルを明示的に指定することもできます。

CLIで明示した値は設定ファイルより優先します。同じ設定をCLIに複数回指定した場合は、最後の値を使います。
`[cdrip]`の未知のキーや、不正な値はエラーになります。`[cdrip]`の未指定の値には、以下の例に記した既定値を使います。
`device`、`permissions`、`filter_title`は省略でき、それぞれ自動検出、umaskから算出、絞り込みなしになります。

設定ファイルの例を示します。

```ini
[cdrip]
device=/dev/cdrom
format={album:n/medium:n/tracknumber:02d}_{title:n}.flac
compression=auto     # auto または 0-8
max_width=512        # カバーアート最大幅(px、1以上)
permissions=664      # 任意の3桁8進数ファイルモード。未指定時はumaskから計算
permission_warnings=true  # true / false（デフォルト: true。falseならchmod/GIO mode warningを非表示）
speed=slow           # slow または fast（デフォルト: slow）
cover_art=auto       # auto / kitty / ascii / none。端末でのプレビュー方式
accuraterip=true     # リップした音声をAccurateRipと照合
discogs=always       # no / always / fallback（カバーアートの優先順。デフォルト: always）
replaygain=true      # true / false（デフォルト: true。false ならトラック単位で即時保存）
playlist=true        # true / false（デフォルト: true。リッピング成功後に <album>.m3u を作成）
recrawl_percent=2    # CDDB候補とMusicBrainzタイトル再検索の曲長許容差（0以上の%、既定値2）
mode=best            # best / fast / default（defaultはbestと同じ）
repeat=false
sort=false
filter_title=         # CDDB候補のタイトルを正規表現でフィルタ（未指定/空=フィルタなし、大文字小文字無視）
auto=false

[read_offset]
# オフセットは測定者が選んだ値を設定。未設定のデバイスは0
# /dev/disk/by-id/usb-VENDOR_MODEL_SERIAL-0:0=6

[cddb]
servers=musicbrainz,freedb_japan,gnudb,dbpoweramp   # カンマ区切りのラベル

[cddb.gnudb]
label=gnudb
host=gnudb.gnudb.org
port=80
path=/~cddb/cddb.cgi

[cddb.dbpoweramp]
label=dbpoweramp
host=freedb.dbpoweramp.com
port=80
path=/~cddb/cddb.cgi

[cddb.freedb_japan]
label=freedb (japan)
host=freedbtest.dyndns.org
port=80
path=/~cddb/cddb.cgi
```

サーバーIDは`[cddb.<server_id>]`セクションで定義され、クエリは`[cddb]`セクションの`servers`で指定された順序で実行されます。
サーバーが設定されていない場合、組み込みの3つのサーバー（musicbrainz, gnudb, dbpoweramp）が使用されます。

特別なサーバーID `musicbrainz` は `[cddb.musicbrainz]` セクション定義を必要としません。

-----

## ソースからのビルド

Debian/Ubuntuでは、ビルドに必要なパッケージを導入してから実行してください。
CMake、Cコンパイラ、C++17対応コンパイラ、Autoconf、Automake、Libtool、Node.js用の[screw-up](https://github.com/kekyo/screw-up)を使います。
Chafaは、固定したsubmoduleからビルドに取り込みます。

```bash
sudo apt-get install build-essential cmake dpkg-dev nodejs npm autoconf automake libtool pkg-config xz-utils \
  libcdio-paranoia-dev libcddb2-dev libebur128-dev libflac++-dev libglib2.0-dev libsoup-3.0-dev libjson-glib-dev libpng-dev libjpeg-dev liblcms2-dev
npm install -g screw-up
git submodule update --init --recursive
./build.sh
```

生成先は`build/deb/`です。CLIと開発用ライブラリのDebianパッケージ、および対応するソースアーカイブが入ります。
既存の配布用コンテナを使う場合は、`./prereq.sh --force`でビルドツールを含むイメージに更新してください。

Chafaの共有ライブラリは`/usr/lib/cdrip/`に配置され、CLIがそこから読み込みます。
改変版ライブラリへの差し替え方、対応ソースの再ビルドと配布条件は、[同梱ライブラリの説明](THIRD_PARTY_ja.md)を参照してください。

## 備考

このソフトウェアにおいて、「CDDB」は特定の製品の用語を指すのではなく、「CDメタデータデータベース」を指します。

## ディスカッションとPR

ディスカッションは、 [GitHubのディスカッションページ](https://github.com/kekyo/scheme-cd-ripper/discussions) を参照して下さい。現在はissueベースのディスカッションを取りやめています。

## License

Under MIT.

同梱するChafaにはLGPLv3以降が適用されます。著作権表示とライセンス全文の場所は[同梱ライブラリの説明](THIRD_PARTY_ja.md)を参照してください。
