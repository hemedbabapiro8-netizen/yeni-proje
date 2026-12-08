# Android Preloader / Bedrock Resource Pack entegrasyonu için uyumluluk ve uygulanabilirlik raporu

**Yazar:** Manus AI  
**Karar:** 1.26.66 için SDK veya Preloader uyumluluğu bugün doğrulanmış değildir. Native modun ARM64 olarak derlenmesi ve `.levipack` biçiminde paketlenmesi uygulanabilirdir. Buna karşılık Minecraft’ın resource pack depolama yoluna sabit erişim, dünyaya katılma ya da indirme tamamlanma hook’u ve sürümden bağımsız native adres/signature kullanımı kodlanmamalıdır.

## 1. 1.26.66 ve SDK uyumluluğu doğrulanabiliyor mu?

**Hayır.** İncelenen resmî ve depo kaynaklarında 1.26.66 için doğrulanmış bir SDK sürümü, Preloader sürüm matrisi, APK `versionCode` kaydı veya bu sürüme ait imza/signature kuralı bulunmuyor. Mojang’ın 2026 numaralandırma açıklaması, 26 önekinin kullanılacağını ve release/patch mantığını açıklıyor; bu açıklama 1.26.66’nın yayımlandığını veya Android native mod API’siyle uyumlu olduğunu doğrulamıyor. [1] [2]

LeviLauncher genel olarak resmî Minecraft APK’sını içe aktarıp birden fazla sürümü yalıtılmış biçimde çalıştırıyor. README’deki genel gereksinimler Android 9/API 28 veya üstü, ARM64 ve Bedrock 1.21.80 veya üstü olarak veriliyor. Bu koşullar 1.26.66 için özel çalışma garantisi değildir. İncelenen destek kayıtlarında 26.60 ve 1.26.50 görülüyor; 26.66 desteği görünmüyor. [3] [4]

LeviLauncher kodu genel bir `System.loadLibrary("preloader")` akışı ve `version.versionCode` ile signature kuralı seçimi içeriyor. Bu mekanizma, hedef APK’nın gerçek `versionCode`, `versionName`, split APK yapısı, imzası, minSdk değeri veya ABI’si ölçülmeden 1.26.66 uyumluluğu kanıtlamaz. [5]

Preloader deposunda kaynakta doğrulanmış sabit bir SDK/API sürüm numarası yoktur. Ayrıca stable, versioned native mod ABI’si uygulanmış bir özellik olarak doğrulanmamıştır. Issue #12, mevcut C++ ABI’nin `std::string`, `std::string_view`, `std::vector` ve `std::function` kullanımı nedeniyle kırılgan olduğunu ve sürümlü ABI ihtiyacını öneri olarak tartışır. [6]

**Uygulama kararı:** İlk teslimi “1.26.66 uyumlu” diye etiketlemeyin. Manifestte yalnızca gerçek test edilen sürümleri listeleyin. 1.26.66 için özel destek ancak hedef APK ölçümü, ilgili Preloader/signature kuralı ve cihaz üstü smoke test tamamlandıktan sonra eklenebilir.

## 2. Hangi API’ler gerçekten mevcut?

Aşağıdaki API’ler LiteLDev `preloader-android` deposunun public başlıklarında doğrulanmıştır. İsimler ve ad alanları kaynakta görülen biçimdedir; `pl::Mod` adlı tekil bir sınıf doğrulanmamıştır. [7] [8]

### Mod yaşam döngüsü ve dizinler

`pl::mod::NativeMod` üzerinde `getDataDir()`, `getConfigDir()`, `getResourceDir()`, `getModDir()`, `getJavaVM()` ve `getLogger()` üyeleri vardır. `pl::mod::ModContext` üzerinde `dataDir()`, `configDir()` ve `resourceDir()` eşdeğerleri vardır. Mod kaydı için `LifecycleFunction`, `ModRegistration`, `PLGetModRegistration()` ve `PL_REGISTER_MOD` tanımlıdır. [7] [9]

`getDataDir()` genel Android depolama API’si değildir. Kaynak semantiğine göre mod kökünün altındaki `<mod root>/data` yolunu döndürür. `getConfigDir()` `<mod root>/config`, `getResourceDir()` ise `<mod root>/resources` yolunu döndürür. Mod kökünün telefondaki mutlak üst yolu kaynaklarda açıklanmaz. [7] [10]

Dizinlerin otomatik oluşturulacağı garanti edilmez. Yazmadan önce `std::filesystem::create_directories(getSelf().getDataDir())` veya `ModContext::dataDir()` için eşdeğer bir çağrı kullanılmalı ve hata kontrol edilmelidir. Bu öneri, doğrulanmış filesystem API’sine dayanır; chmod veya Android `Context` API’si için Preloader karşılığı doğrulanmamıştır. [10]

### Yapılandırma

`pl::config::defaultConfigPath()`, `defaultSchemaPath()`, `loadConfig(...)`, `saveConfig(...)` ve `ConfigFile<T>` doğrulanmış yapılandırma API’leridir. Varsayılan dosyalar mod config dizinindeki `config.json` ve `config.schema.json` olarak tanımlanır. Typed load/save ile reflection tabanlı serialize/deserialize da başlıklarda yer alır. [11]

Kullanıcı onayı, son onay zamanı ve bildirim gösterildi bilgisi bu config alanında tutulabilir. Bu saklama, Minecraft resource pack klasörüne veya Android’in ortak depolama alanına erişim gerektirmez.

### Mod menüsü ve giriş

`pl::modmenu::registerModule(const ModuleInfo&)`, `registerButton(const ButtonInfo&)`, `submitDrawCommands(...)`, `unregisterModule`, `setModuleEnabled`, çizim komutları, font/görüntü/button kayıtları ile menü açma-kapama ve builder yardımcıları doğrulanmıştır. [12]

`pl::input::registerTouchCallback`, `registerKeyCallback`, `registerTextInputCallback`, `registerMouseCallback`, `showKeyboard`, `hideKeyboard` ve `openDocument(std::string, DocumentCallback) -> bool` doğrulanmıştır. `PLRequestDocument` adlı C ABI fonksiyonu da başlıkta tanımlıdır. [13]

Bu API listesinde ayrıca “onay penceresi oluştur” veya sistem notification API’si doğrulanmamıştır. Bu nedenle uygulama, doğrulanmış mod menüsü çizim ve button kayıtlarını kullanarak kendi onay durumunu gösterebilir. Kaynakta olmayan bir modal sınıfı, notification hook’u veya callback adı eklenmemelidir.

### Log, platform ve bellek

`pl::log::Logger::getOrCreate(...)` ile `info`, `debug`, `warn` ve `error` metotları doğrulanmıştır. Android log sistemine yazma desteği vardır. `pl::platform` başlığında `setClipboardText` ile `httpGet`/`HttpResponse` bulunur; `getDataDir()` bu başlıkta yoktur. [14]

`pl::memory::hook`, `unhook`, `HookHandle` ve `resolveSignature`/`resolveSignatures` doğrulanmıştır. Signature parser geçersiz veya boş pattern, modül içinde eşleşmeme ve benzeri durumlarda `0` döndürebilir. Hook çağrısı null hedef/detour/original işaretçilerini ve GlossHook kurulum hatalarını reddedebilir. [15] [16]

Bu API’ler fonksiyonun gerçek prototipini, çağrı konvansiyonunu, ARM64 ABI’sini veya hedef oyun binary’siyle sürüm uyumunu doğrulamaz. Adres, offset, sembol veya byte signature yalnızca hedef build için ayrı ayrı doğrulanırsa kullanılabilir. [15] [16]

## 3. Resource Pack depolama konumu erişilebilir mi?

**Minecraft’ın 1.26.66 Android resource pack konumuna doğrudan ve garanti edilmiş erişim doğrulanamıyor.** Microsoft belgeleri Bedrock içerik ağacını `*root storage location*/games/com.mojang/` altında modeller. Bu ağacın altında `resource_packs`, `behavior_packs`, `skin_packs`, `minecraftWorlds` ve `logs` gibi mantıksal klasörler bulunur. `*root storage location*` gerçek bir sabit Android mutlak yolu değildir. [17] [18]

Belgeler, telefon veya SD kart kurulumuna göre kökün değişebileceğini belirtir. Server veya Realm’den otomatik indirilen resource packlerin fiziksel yolu, UUID/adlandırma biçimi, sıkıştırılmış ya da açılmış durumu ve cache temizleme politikası açıklanmamıştır. 1.26.66’ya özgü depolama değişikliği de resmî sürüm kaydıyla doğrulanmamıştır. [17] [19]

Preloader modunun kendi veri alanı ile Bedrock’ın resource pack alanı farklı şeylerdir. `getDataDir()` yalnızca mod kökünün altındaki `data` dizinini verir. Bu API, Minecraft’ın ortak `games/com.mojang` ağacını veya başka bir uygulamanın özel alanını vermez. [10]

**Uygulama kararı:** Sabit `/storage/emulated/0/...`, `/Android/data/...`, `Context.filesDir` veya `Context.cacheDir` yolunu Bedrock server pack kaynağı olarak kodlamayın. Bu yolların birinin 1.26.66’da gerçek indirme alanı olduğu doğrulanmamıştır.

## 4. SAF ve scoped storage sınırları

Android 10/API 29 ve sonrasında scoped storage, diğer uygulamaların app-specific alanlarına erişimi sınırlar. Uygulama kendi `filesDir` ve `cacheDir` alanlarına izin istemeden erişebilir. Başka uygulamaların internal veya app-specific external alanlarına genel dosya yolu üzerinden erişemez. Android 11’i hedefleyen uygulamada `requestLegacyExternalStorage` bu modeli geri açmaz. [20] [21]

Storage Access Framework (SAF) fiziksel yol değil, kullanıcı tarafından seçilmiş dosya veya dizin için `content://` URI verir. `ACTION_OPEN_DOCUMENT` tek dosya seçimi, `ACTION_OPEN_DOCUMENT_TREE` ise seçilen dizin ağacı ve altındaki dosyalar için yetki sağlar. `takePersistableUriPermission` uygun read/write bayrakları ve provider desteğiyle bu yetkiyi yeniden başlatmalar arasında korur. [20] [22]

`ACTION_OPEN_DOCUMENT_TREE` tüm dosya sistemini açmaz. Android 11 ve üstünde internal storage kökü, üreticinin reliable saydığı SD kart kökü ve `Download` seçimi engellenebilir. `Android/data` ve `Android/obb` ile alt dizinleri de bu akıştan seçilemez. SAF yetkisi seçilen URI ve provider’ın sunduğu kapsamla sınırlıdır. [20] [22]

Document provider yerel disk, USB veya bulut depolama sunabilir. Bu nedenle URI’yi normal filesystem yolu gibi dönüştürmek doğru değildir. Yazma, silme ve benzeri işlemler `Document.COLUMN_FLAGS` üzerinden kontrol edilmelidir. [22]

`FileObserver` yalnızca erişilebilen gerçek dosya yollarını inotify üzerinden gözlemler. `CREATE`, `MODIFY`, `CLOSE_WRITE`, `MOVED_TO`, `DELETE` ve `DELETE_SELF` olaylarını bildirir; izlenen yolun başlangıçta mevcut olması ve gözlemci referansının canlı tutulması gerekir. Callback ayrı bir thread’de çalışır. [23]

Bu yüzden SAF ile seçilen `content://` URI’yi doğrudan `FileObserver` yoluna çevirmeyin. SAF seçimi için URI tabanlı okuma ve izin akışı kullanın. Gerçek dosya yolu erişilebilen bir mod dizininde ise `FileObserver` yalnızca hazırlık sinyali olarak kullanılabilir.

## 5. Onay pencereli ve tekrar bildirim göstermeyen güvenli mimari

Güvenli tasarım, Bedrock’ın dünyaya katılma veya resource pack indirme callback’ine dayanmaz. İncelenen resmî Script API kaynaklarında bu amaç için belgelenmiş kararlı bir event doğrulanmamıştır. Native hook, symbol, offset veya byte signature da hedef sürüm ve prototip doğrulanmadan kullanılmamalıdır. [24] [15] [16]

Önerilen akış şöyledir:

1. Mod yüklenirken `ModContext` veya `NativeMod` üzerinden kendi `configDir()` ve `dataDir()` yollarını alın. Gerekli klasörü `create_directories` ile oluşturun ve hata durumunda özelliği kapatın. [7] [10]
2. Yapılandırmada `schemaVersion`, `approvalState`, `approvedPackUuid`, `approvedPackVersion`, `lastObservedDigest` ve `notificationShown` gibi alanlar tutun. Alan adları uygulama verisidir; bunları doğrulanmamış oyun API’si gibi sunmayın.
3. İlk çalıştırmada `notificationShown=false` ise mod menüsünde bir onay görünümü açın. Görünüm için yalnızca doğrulanmış `registerModule`, `registerButton` ve çizim komutlarını kullanın. Kaynakta özel modal API’si bulunmadığı için “onay penceresi” uygulama içi çizilmiş bir panel olarak ele alınmalıdır. [12]
4. Kullanıcı “Onayla” düğmesine basmadan herhangi bir pack işleme, dışarı gönderme veya otomatik işlem başlatmayın. “Reddet” seçeneği özelliği kapatsın ve reddetme durumu da config’e yazılsın.
5. Onay başarılı biçimde kaydedildikten sonra `notificationShown=true` ve onaylanan pack kimliği/sürümü saklansın. Bir sonraki açılışta bildirim gösterilmesin.
6. Pack doğrulaması gerekiyorsa yalnızca kullanıcının yetki verdiği mod dizini veya SAF URI üzerinde yapın. Resource pack manifestindeki `header.uuid`, `header.version`, `header.min_engine_version` ve resource modülünün UUID/version/type alanlarını kontrol edin. [25]
7. Dosya olayını tamamlanma kanıtı saymayın. `CLOSE_WRITE` veya `MOVED_TO` yalnızca aday dosyanın değişiminin bittiğine dair heuristik sinyaldir. Worker thread’de dosyanın tamamını okuyun, manifesti ayrıştırın ve bütünlük özeti üretin. Ana thread’de ağır I/O yapmayın. [23] [25]
8. Dosya okunamıyor, URI yetkisi yok, manifest geçersiz, hash değişmiş veya sürüm eşleşmiyorsa fail-closed davranın. Kullanıcıya bir hata durumu gösterin; hook, adres veya gizli yolu denemeyin.
9. Tekrar bildirim mantığı yalnızca yerel state’e bağlı olsun. Bildirim, aynı `approvedPackUuid`, version ve digest için bir kez gösterilsin. Yeni bir digest veya kullanıcı onayı gerektiren yeni bir paket geldiğinde yeni onay isteyin.
10. Uygulama kapanırken watcher ve callback yaşam döngüsünü durdurun. Loglarda yalnızca mod yolu, URI’nin kendisi yerine güvenli bir tanımlayıcı ve doğrulama sonucu tutulmalıdır.

Bu mimari, “oyuncu dünyaya katıldı” bilgisini üretmez. Yalnızca kullanıcının seçtiği veya modun yetkili olduğu dosya alanında bir pack artefaktını doğrular. Dünyaya katılma kanıtı gerekiyorsa bunun için ayrı, belgelenmiş bir oyun API’si gerekir; incelenen kaynaklarda böyle bir API yoktur. [24]

## 6. Hangi noktalar doğrulanamadığı için kodlanmamalı?

Aşağıdaki maddeler kaynaklarda doğrulanmadığı için üretim kodunun parçası olmamalıdır:

- 1.26.66 veya 26.66 için kesin SDK/Preloader uyumluluk etiketi.
- 1.26.66 Android APK’sının gerçek `versionCode`, versionName, split yapısı, minSdk’si, imzası veya cihaz üstü ABI eşleşmesi.
- Minecraft’ın server/Realm resource packlerini yazdığı kesin mutlak Android yolu.
- `resource_packs` klasörüne uygulama dışından veya başka uygulamanın sandbox’ından doğrudan erişim.
- `Context.filesDir` ya da `Context.cacheDir` yolunun Bedrock server pack cache’i olduğu iddiası.
- SAF URI’nin fiziksel dosya yoluna çevrileceği varsayımı.
- 1.26.66’da resource pack indirme tamamlanma callback’i veya dünyaya katılma callback’i.
- Preloader kaynaklarında bulunmayan notification, modal, chmod, Android permission veya özel filesystem API’leri.
- Hedef prototipi, çağrı konvansiyonu ve oyun build’i doğrulanmamış hook, symbol, offset ve byte signature’lar.
- ARM64 kütüphanesinin belirli bir cihazda veya belirli Minecraft sürümünde çalışacağı garantisi.

## 7. ARM64 ve `.levipack` için uygulanabilir build planı

### Kaynak ve sürüm sabitleme

QYCottage şablonu CMake 3.22, C++20, PIC ve Android NDK ile native mod üretir. Şablon Preloader Android için `GIT_TAG 0.2.2` kullanır. Paketleme betiği Ninja, Android API 28 ve `c++_shared` varsayılanlarını kullanır; NDK tercihi `28.2.13676358` olarak görünür. [26] [27]

İlk build ortamını bu değerlerle sabitleyin. Preloader deposunun güncel `main` dalını belirsiz bir bağımlılık olarak kullanmak yerine, şablonda görülen tag’i veya proje tarafından ayrıca doğrulanmış commit’i kilitleyin. 1.26.66 için uyumluluk iddiası eklemeyin.

### ARM64 derlemesi

CMake ABI olarak `arm64-v8a` seçin. Preloader CMake’i Android toolchain’i kabul eder ve `arm64-v8a` için `lib/ARM64/libGlossHook.a` seçer. `armeabi-v7a` için ayrı `lib/ARM/libGlossHook.a` bulunur; diğer ABI’ler fatal hata ile reddedilir. [28]

Uygulanabilir sıra:

1. Android NDK, CMake ve Ninja sürümlerini sabitleyin.
2. Şablondaki `CMakeLists.txt`, `manifest.json.in`, `src` ve `scripts/package.ps1` akışını temel alın.
3. `ANDROID_ABI=arm64-v8a`, API 28 ve C++20 ile configure edin.
4. Önce `levi_generate_config`, sonra native `.so` build hedefini çalıştırın.
5. ELF çıktısında ABI’nin AArch64 olduğunu doğrulayın ve bağımlılıkların hedef runtime ile uyumunu kontrol edin.
6. Mod başlatma, config dizini oluşturma, onay state’i ve hata durumlarını gerçek cihazda test edin.

Şablon iki ABI’yi de kabul etse de launcher’ın resmî Android kontrol listesi native modlar için ARM64 derlenmesini ister. Bu nedenle ilk teslim ARM64 olmalıdır. `armeabi-v7a` yalnızca ayrıca test edilirse paketlenmelidir. [26]

### Manifest ve paket yerleşimi

Manifest alanlarını `type=preload-native`, `name`, `author`, `version`, `entry`, isteğe bağlı `icon` ve `minecraft_versions` ile doldurun. `entry`, mod dizinine göre göreli `.so` yoludur. `minecraft_versions` exact sürümleri ve `*` önekli wildcard’ları destekler; boş veya eksik değer tüm sürümler anlamına gelebilir. Uyumluluğu doğrulanmamış 1.26.66’yı geniş wildcard ile yanlışlıkla destekli göstermeyin. [26]

Üretilecek arşivin iç yapısı şu olmalıdır:

```text
<MOD_ID>/manifest.json
<MOD_ID>/lib<MOD_LIBRARY_NAME>.so
<MOD_ID>/config/config.json
<MOD_ID>/config/config.schema.json
```

Config dosyaları opsiyoneldir; ilk çalıştırmada oluşturulacaklarsa kaynak pakete eklenmeleri şart değildir. `manifest.json` ve `.so` ise ARM64 tesliminin temel parçalarıdır. [26]

Paket hedefi `levi_package` olarak tanımlanmıştır. Şablon önce `package/<MOD_ID>` dizinini oluşturur, sonra `cmake -E tar` ve `--format=zip` ile `<MOD_ID>-<MOD_VERSION>-<ANDROID_ABI>.levipack` üretir. [26] [27]

### Teslim öncesi doğrulama

Teslim paketini açıp arşivin ZIP biçimini doğrulayın. Kök altında beklenmeyen mutlak yol veya üst dizin bulunmadığını kontrol edin. `manifest.json` içindeki `entry` yolunun gerçek `.so` dosyasına işaret ettiğini kontrol edin. `.so` dosyasının ARM64 olduğunu kontrol edin. Config JSON ve schema JSON varsa JSON sözdizimini doğrulayın.

Ardından iki aşamalı cihaz testi uygulayın. İlk aşamada modun yüklenmesi, log üretmesi, kendi data/config dizinlerini oluşturması ve onay panelini bir kez göstermesi test edilir. İkinci aşamada aynı pack/digest ile yeniden başlatma yapılır; bildirim tekrar görünmemeli ve kullanıcı reddetmişse otomatik işlem yapılmamalıdır.

Launcher belgeleri `.levipack` içe aktarmayı veya açılmış mod dizinini native-mod konumuna kopyalamayı tarif eder. Launcher’ın Android tarafındaki kesin mutlak native-mod yolu kaynaklarda doğrulanmadığı için teslim talimatında bu iki belgelenmiş akıştan birini kullanın; sabit cihaz yolu yazmayın. [26]

## Son karar

ARM64 native mod ve ZIP biçimli `.levipack` teslimi, doğrulanmış Preloader başlıkları ve şablon paketleme hedefleri kullanılarak uygulanabilir. Modun kendi `data` ve `config` alanlarında çalışan, kullanıcı onayını config ile bir kez saklayan ve dosya doğrulamasında fail-closed davranan mimari de uygulanabilir.

1.26.66 için sürüm uyumluluğu, Minecraft resource packlerinin gerçek Android depolama yeri ve dünyaya katılma/indirme tamamlanma hook’u doğrulanmadığı için bu üç noktaya dayalı kod üretime alınmamalıdır.

## References

[1]: https://www.minecraft.net/en-us/article/minecraft-new-version-numbering-system "Minecraft new version numbering system"
[2]: https://www.minecraft.net/en-us/article/minecraft--bedrock-edition-26-66-changelog "Minecraft Bedrock Edition 26.66 changelog"
[3]: https://github.com/LiteLDev/LeviLauncher-Android "LeviLauncher Android repository"
[4]: https://github.com/LiteLDev/LeviLauncher-Android/releases "LeviLauncher Android releases"
[5]: https://raw.githubusercontent.com/LiteLDev/LeviLauncher-Android/main/README.md "LeviLauncher Android README"
[6]: https://github.com/LiteLDev/preloader-android/issues/12 "Stable versioned native mod ABI issue"
[7]: https://raw.githubusercontent.com/LiteLDev/preloader-android/main/include/pl/Mod.hpp "Preloader Mod.hpp"
[8]: https://api.github.com/repos/LiteLDev/preloader-android/git/trees/main?recursive=1 "Preloader Android repository tree"
[9]: https://github.com/LiteLDev/preloader-android "Preloader Android repository"
[10]: https://levimc.org/LeviLamina/developer_guides/android/api/mod/ "LeviLamina Android mod API guide"
[11]: https://raw.githubusercontent.com/LiteLDev/preloader-android/main/include/pl/Config.hpp "Preloader Config.hpp"
[12]: https://raw.githubusercontent.com/LiteLDev/preloader-android/main/include/pl/ModMenu.hpp "Preloader ModMenu.hpp"
[13]: https://raw.githubusercontent.com/LiteLDev/preloader-android/main/include/pl/Input.hpp "Preloader Input.hpp"
[14]: https://raw.githubusercontent.com/LiteLDev/preloader-android/main/include/pl/Platform.hpp "Preloader Platform.hpp"
[15]: https://raw.githubusercontent.com/LiteLDev/preloader-android/main/include/pl/memory/Hook.hpp "Preloader Hook.hpp"
[16]: https://raw.githubusercontent.com/LiteLDev/preloader-android/main/include/pl/memory/Signature.hpp "Preloader Signature.hpp"
[17]: https://learn.microsoft.com/en-us/minecraft/creator/documents/gettingstarted?view=minecraft-bedrock-stable "Minecraft Bedrock getting started"
[18]: https://learn.microsoft.com/en-us/minecraft/creator/documents/contenterrorlog?view=minecraft-bedrock-stable "Minecraft Bedrock content error log"
[19]: https://feedback.minecraft.net/hc/en-us/sections/360001186971-Release-Changelogs "Minecraft release changelogs"
[20]: https://developer.android.com/about/versions/11/privacy/storage "Android 11 storage updates"
[21]: https://developer.android.com/training/data-storage/app-specific "Android app-specific storage"
[22]: https://developer.android.com/training/data-storage/shared/documents-files "Android documents and files"
[23]: https://developer.android.com/reference/android/os/FileObserver "Android FileObserver reference"
[24]: https://learn.microsoft.com/en-us/minecraft/creator/scriptapi/?view=minecraft-bedrock-stable "Minecraft Bedrock Script API reference"
[25]: https://learn.microsoft.com/en-us/minecraft/creator/reference/content/addonsreference/packmanifest?view=minecraft-bedrock-stable "Minecraft pack manifest reference"
[26]: https://github.com/QYCottage/levilauncher-android-mod-template "LeviLauncher Android mod template"
[27]: https://raw.githubusercontent.com/QYCottage/levilauncher-android-mod-template/main/scripts/package.ps1 "LeviLauncher mod template packaging script"
[28]: https://raw.githubusercontent.com/LiteLDev/preloader-android/main/CMakeLists.txt "Preloader Android CMake configuration"
[29]: https://raw.githubusercontent.com/LiteLDev/preloader-android/main/src/pl/memory/Hook.cpp "Preloader Hook implementation"
[30]: https://raw.githubusercontent.com/LiteLDev/preloader-android/main/src/pl/memory/Signature.cpp "Preloader Signature implementation"
[31]: https://github.com/LiteLDev/LeviLauncher-Android "LeviLauncher Android launcher source"
[32]: https://github.com/QYCottage/levilauncher-android-mod-template/blob/main/CMakeLists.txt "LeviLauncher mod template CMake"
[33]: https://github.com/QYCottage/levilauncher-android-mod-template/blob/main/manifest.json.in "LeviLauncher mod template manifest"
[34]: https://levimc.org/tutorials/develop/first-android-mod/ "LeviLamina first Android mod tutorial"
