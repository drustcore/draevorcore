# Tanaan Jungle Intro — Otomatik Fix Pass (2026-09-23)

Çalışma sırası: **AUDIT → DOĞRULA → YEDEKLE → DÜZELT → COMPILE → TEST → RE-AUDIT**.
Denetim raporu: [`docs/TANAAN_INTRO_QUEST_CHAIN_AUDIT.md`](../../../docs/TANAAN_INTRO_QUEST_CHAIN_AUDIT.md).

## 1. Başlangıç durumu ve yedekler

| Ne | Nerede |
|---|---|
| Branch / commit | `master` @ `462f837562ad8c43e402a83dd096b80ffdd6be62` (+ fix öncesi 11 dosyada commitlenmemiş değişiklik) → `00_git_state.txt` |
| Fix öncesi commitlenmemiş değişikliklerin tamamı | `src_backup/working_tree_uncommitted_before_fix.patch` |
| Değişen C++ dosyalarının fix öncesi kopyaları + SHA1 | `src_backup/*.before_fix`, `src_backup/sha1_before_fix.txt` |
| Değişen / ilgili DB satırları (`REPLACE INTO`, geri yüklenebilir) | `db_backup/*.sql` (quest_template, quest_template_objective, creature_queststarter/ender, creature_template, creature, conditions) |
| Her SQL değişikliği için ayrı rollback | `sql/update/world/2026_09_23_0[2-9]_*_rollback.sql` |

Kaynak önceliği: LIVE DB = mevcut durum; MCP/DUMP ve `uwow`, `world` DB'leri = referans; kaynak kod = davranışın nihai doğrulaması. Bu fix pass için ek olarak iki bağımsız referans DB (`uwow`, `world`) kullanıldı. Bu DB'ler aynı MySQL sunucusunda duruyor ve denetimde kullanılmamıştı.

## 2. Yeniden doğrulama sonucu ve yapılanlar

| Madde | Doğrulama | Yapılan | Dosya |
|---|---|---|---|
| **BUG-1** 36881 çakışması | **Kesinleşti.** 36881 = "The Dark Portal" (dump/MCP, `uwow`, `world`). Core da aynısını varsayıyor: `Player.cpp:4719` 90. seviyede 36881'i otomatik ekliyor (*"starting WoD missions"*), `blasted_lands.cpp` onu Dark Portal alternatifi sayıyor. LIVE'daki "Blackwing Lair Attunement" upstream base'den geliyor (`sql/old/base/worldlive`, `welder/master` merge). **Hiçbir kaynakta bu başlıkta bir quest yok.** Classic BWL attunement her kaynakta 7761 "Blackhand's Command". Ölçülen etki: 63 karakterden **60**'ının log'unda seviye 58 BWL quest'i takılı. | **Kısmi, silmeden:** (a) `Player.cpp` 36881'i yalnızca template'i gerçekten WoD intro quest'i ise (QuestSort −402) otomatik ekliyor. (b) 36881 Tanaan haritasında (1265) alınamıyor ve işaret göstermiyor. (c) 35933/34392/34393/34420 yalnız 1265'te alınabiliyor, yani Dustwallow'daki Khadgar kopyası Tanaan quest'i vermiyor. (d) `blasted_lands.cpp` artık 36881'e bakmıyor. | SQL `_07`, `Player.cpp`, `blasted_lands.cpp` |
| **BUG-2** 34393/34420 auto-complete | Doğrulandı: `IsAutoComplete()` (QuestDef.cpp:256), `CanRewardQuest` (Player.cpp:19141), `ChooseReward` (QuestHandler.cpp:467), uzaktan auto-submit (QuestHandler.cpp:668). Beş objective'in de gerçek credit kaynağı var. Üç Mark için `SpellEffect.dbc` doğrulandı: 166322→78885, 159279→78886, 159281→78887 (effect 134). | 34393: `Method=2`, AUTOCOMPLETE (0x100000) kaldırıldı. AUTO_TAKE (0x200000) **bilerek korundu**: bu core'da sadece zincirdeki bir sonraki quest'in otomatik teklifini sürüyor (QuestHandler.cpp:490/523) ve aynı şekilde 34392/34425/34442/34445'te de kullanılıyor. 34420: `Method=2`. | SQL `_02` |
| **BUG-3** 34398 | Doğrulandı: ön koşul 35500'ün hedefi 82918'in hiç spawn'ı yok. Referans: Prev 0, MinLevel 90, "The Dark Portal". | Prev 0, MinLevel 90, başlık düzeltildi. ExclusiveGroup bilerek 0 bırakıldı (36881 bu DB'de başka bir quest). | SQL `_03` |
| **BUG-4** 33868/34575 intro başında | Doğrulandı: referanslarda NPC starter'ı yok; script `AddQuest` ile veriyor (tanaan_jungle.cpp:5096/5110). | Starter satırları silindi. | SQL `_04` |
| **BUG-5** 34423 yalnız Alliance | Doğrulandı: ırk maskesi + −34422 grubu nedeniyle Horde DB yolundan alamıyordu. | 34423 tüm ırklara açıldı (67108863). 34422/35240'ın ExclusiveGroup'u 0. | SQL `_05` |
| **BUG-6** Thrall ScriptName | Doğrulandı (kaynakta sınıf yok, referans `world`'de boş). | ScriptName `''`. | SQL `_06` |
| **BUG-7** 785560/827810 | Doğru ID doğrulanamadı: MCP'de "Haomi" yok, "Ariok" vanguard girdisi yok. | **Değiştirilmedi** (ID uydurulmadı). Etkisi olmayan ölü kod dalları. | — |
| **BUG-8** gizli quest'ler | Hiçbir yoldan verilmiyorlar, etkisi yok. | Değiştirilmedi (düşük öncelik). | — |
| **MUHTEMEL-1** yinelenen script adı | Doğrulandı: `ScriptRegistry::AddScript` aynı isimdeki ikinci script'i sessizce atıyor (ScriptMgr.cpp ~160). | Ölü kayıt `AddSC_tanaan_jungle`'dan kaldırıldı. Yeniden adlandırılmadı, çünkü yeni ad "script name not assigned" hatası üretirdi. | `tanaan_jungle.cpp` |
| **MUHTEMEL-2** Cho'gall/Teron'gor | Referanslar bu NPC'lere script bağlamıyor ve `creature_text` satırları yok. `BeenCastOnTeron()` hiçbir yerde okunmuyor. | Script **bağlanmadı**; `SetCastOnTeron` quest kontrolünün içine alındı. | `tanaan_jungle.cpp` |
| **MUHTEMEL-3** guardian AI paylaşılan template'lerde | Doğrulandı: 12922'nin 6 spawn'ı map 870'te; Tanaan'da hiçbir script 12922/42874 çağırmıyor; referanslarda ScriptName yok. | 12922/42874 ScriptName `''`. 12922'nin mevcut SmartAI'ı (Firebolt) yeniden devreye giriyor. | SQL `_06` |
| **MUHTEMEL-4** blasted_lands 36881 | BUG-1 ile birlikte | 36881 kontrolleri kaldırıldı; 996. satırdaki her zaman true olan koşul düzeltildi. | `blasted_lands.cpp` |
| **MUHTEMEL-5** operatör önceliği | Doğrulandı | Parantezler düzeltildi. | `tanaan_jungle.cpp` |

### Bu pass sırasında ortaya çıkan iki ek sorun

1. **Başka bir oturumun geri dönüşü:** 21:55'te ayrı bir oturum `tools/tanaan_audit/out/proposals_verification_pass/proposal_0007_requiredraces_swap.sql` dosyasını uyguladı ve 35241/35242'nin ırklarını değiştirdi. Dayanağı header'daki enum adları ile iki kod yorumuydu, ama bu etiketler kendileri ters:
   - 35241: "*the grieving **orc***", ender **Thrall**, Horde 35005'e bağlı.
   - 35242: "*the grieving **draenei***", ender **Vindicator Maraad**.

   Veri eski (doğru) haline döndürüldü (SQL `_08`). Enum adları ve yorumlar düzeltildi, script'lerin kontrol ettiği ID'ler aynı kaldı. Tekrar uygulanmaması için `proposal_0007` yanına not bırakıldı.
2. **Ana zinciri atlama (simülasyonla bulundu):**
   - 34421 ve 35241'in `NextQuestId=35005` değerleri nedeniyle Horde, Heartblood'daki iki yan quest'le "Prepare for Battle"a ve oradan The Home Stretch'e kadar Kargathar, KYH ve Umbral Halls'u atlayabiliyordu.
   - BUG-5 değişikliğinden sonra 35240 da Alliance'a Blaze of Glory'yi atlatacaktı.

   Referansta üçünün de Next/Chain değeri yok. Hepsi 0 yapıldı (SQL `_09`).

## 3. COMPILE

`MSBuild build/src/server/worldserver/worldserver.vcxproj -p:Configuration=RelWithDebInfo -p:Platform=x64 -m`: iki derleme de **EXIT=0** (`build_worldserver.log`, `build_worldserver_2.log`). Değişen satırlarda yeni uyarı yok. Yeni binary: `build/bin/RelWithDebInfo/worldserver.exe`.

## 4. TEST

| Test | Sonuç |
|---|---|
| Sunucu başlatma (yeni binary, canlı DB) | "World initialized in 0 minutes 58 seconds". Yüklemede condition, quest ve script hata sayıları referans log (`worldserver_console_pg4.log`) ile birebir aynı (720 / 4058 / 432). Değiştirilen quest, condition veya script ile ilgili yeni hata yok. Log: `build/bin/RelWithDebInfo/worldserver_console_tanaanfix2.log`. |
| Quest akış simülasyonu (`quest_flow_sim.py`, core'un CanTakeQuest kurallarının Python kopyası) | Fix öncesi değerler: **1/9**. Canlı DB: **9/9**. Horde ve Alliance intronun başından Frostfire / Shadowmoon hand-off quest'ine kadar yalnız DB kurallarıyla ilerleyebiliyor (script-only adım kalmadı). Çıktı: `quest_flow_sim_result.txt`. |
| Oyun içi test | **Yapılmadı** (istemci yok). Bkz. §6. |

## 5. RE-AUDIT

- `reaudit_fix_items.py`: **20/20 PASS** (`reaudit_fix_items_result.txt`).
- Mevcut `tools/tanaan_audit/audit.py`, ayrı klasöre (`reaudit/`) yeniden çalıştırıldı: 38 → 37 bulgu (BUG-6 çözüldü). Kalan bulgular bu pass'in bilerek dokunmadığı maddeler: BUG-7, çift spawn'lar, eksik efekt GO'ları, spawn'sız credit/summon NPC'leri.

## 6. Açık kalanlar / karar gerektirenler

1. **BUG-1'in kalan kısmı (sahip kararı gerekli).** Şunlar dokunulmadan duruyor:
   - 36881 BWL satırı ve kırık objective'i (275352, ObjectID 0)
   - 78558 ↔ 36881/7490/7495 ilişkileri
   - 7490/7495'in `PrevQuestId=36881` değeri
   - Dustwallow Khadgar spawn'ı (210219546)
   - 60 karakterin log'undaki 36881

   Seçenekler: (a) BWL içeriğini, sahibinin belirleyeceği yeni bir ID ve ayrı bir NPC entry'sine taşıyıp 36881'i referans "The Dark Portal" haline geri getirmek; (b) BWL içeriğini kaldırmak; (c) olduğu gibi bırakmak (bu pass'teki kısmi düzeltmeler etkiyi Tanaan'dan izole ediyor).
2. **Oyun içi test edilmesi gerekenler:**
   - Portal's Power objective'leri artık gerçekten gerekli mi?
   - Horde'da Altar Altercation normal yoldan alınıyor mu?
   - Home Stretch sonrası 33868/34575 otomatik geliyor mu?
   - Blasted Lands'teki "FOR AZEROTH!" yalnız 34398 aktifken mi görünüyor?
   - Vengeance quest'leri doğru fraksiyona mı açılıyor?
3. **Denetimden kalan test maddeleri:** TEST-1…TEST-12. Ek olarak simülasyon Blackrock Quarry'de iki gevşeklik gösterdi: 34958/34987 üzerinden 34925'e ulaşılabildiği için 34442 atlanabiliyor, 34437 ise zaten opsiyonel. Bunlar faz script'lerine bağlı olabileceği için değiştirilmedi.
4. **Önceden var olan, değişmeyen:** Quest 34422'nin SourceItemId'si olan item 113191 yok. Log bunu raporluyor, ama 8 karakter quest'i tamamlamış (akış sahne script'iyle çalışıyor).
5. Değişiklikler **commitlenmedi.**

## 7. Geri alma

SQL'i ters sırada uygula: `_09_…_rollback.sql` → `_08` → `_07` → `_06` → `_05` → `_04` → `_03` → `_02`.

Kaynak dosyalar için `src_backup/*.before_fix` kopyalarını geri koy (fix öncesi commitlenmemiş değişiklikler dahil), sonra worldserver'ı yeniden derle.
