# MZ Macro Bot

Geometry Dash 2.2091 / Geode 6.1.0 için click makro botu (Windows + Android).

## Kullanım
1. Bölüme gir, durdur, **FPS Visuals** butonuna bas.
2. **REC**: bölüm baştan başlar ve click'lerin kaydedilir. Ölürsen kayıt sıfırlanır (practice'te
   checkpoint'e geri sarar), bölümü bitirirsen `<bölüm> auto` adıyla otomatik kaydedilir.
   Yarıda kaydetmek için durdur > isim yaz > **Kaydet**.
3. Oynatmak için listede makronun yanındaki oynat butonuna bas. Çalan makronun oynat butonunun
   altında **Durdur** çıkar.

| Ayar | Ne yapar |
| --- | --- |
| Speedhack | 0.05x - 10x. "Speed ses" müziği de aynı oranda hızlandırır. |
| TPS Bypass | 240 - 1920. Makro kendi TPS'ini saklar, oynatırken otomatik kullanılır. |
| Seed | Random trigger'ları sabitler: aynı seed her denemede aynı sonucu verir. Makro kendi seed'ini saklar. |
| Noclip | Ölümü engeller. |
| Safe Mode | Hile açıkken yüzde/yıldız kaydedilmez (varsayılan açık). |

## StartPos
Baştan kaydedilen makro herhangi bir StartPos'tan oynatılabilir: bot StartPos'un süresine karşılık gelen
tick'i bulup oradan devam eder. StartPos'tan kayıt da alınabilir. Platformer'da makro başladığı yerden sayılır.

## Makro dosyası
`<mod save>/macros/<isim>.mzmacro`, düz JSON. Sadece click tutar, konum verisi yoktur:
`"inputs": [[tick, tuş, player2, basılı], ...]` (tuş: 1 zıpla, 2 sol, 3 sağ). `timeline`
sadece `[tick, bölüm süresi]` tutar ve StartPos için kullanılır.

## Derleme
GitHub'a push'layınca Actions üç platformu derleyip tek `.geode` üretir. Yerelde: `geode build`.

## Kod yapısı
* `src/core/` oyundan bağımsız: makro, kayıt/oynatma motoru, tick saati, JSON. Testi: `tests/`
* `src/Bot.*` motor ile oyun arasındaki köprü
* `src/hooks/` `Physics` (TPS + input), `Level` (reset, checkpoint, noclip, safe mode), `Speedhack`, `Pause`
* `src/ui/MacroPopup.*` pause menüsündeki ekran
