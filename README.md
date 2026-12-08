# Resource Pack Saver

Bu proje LeviLauncher Android Preloader SDK `0.2.2` ve CMake tabanlı Android native mod şablonunu kullanır. Hedef ABI yalnızca `arm64-v8a` olarak sınırlandırılmıştır. `manifest.json` içindeki hedef tam olarak `1.26.66` değeridir; ancak 1.26.66 için SDK/Preloader uyumluluğu ve cihaz üstü test bu çalışma ortamında doğrulanmadığı için bu değer bir uyumluluk garantisi değildir.

## Güvenlik davranışı

Mod yalnızca `config/config.json` içindeki `sourceDirectory` ile açıkça yapılandırılmış, modun gerçekten okuyabildiği dizini tarar. Minecraft’ın özel uygulama verilerine, root gerektiren alanlara veya sabit tahmin edilmiş `/storage/emulated/0`, `/Android/data` yollarına erişmeye çalışmaz.

`autoSave` kod tarafından daima `false` tutulur. Yeni ve geçerli bir Resource Pack bulunduğunda kopyalama yapılmaz; aday paket için Mod Menu üzerindeki **Kopyala** veya **Atla** eylemi beklenir. Aday görünümünde paket adı, boyutu ve manifest sürümü gösterilir. Aynı UUID/sürüm/boyut anahtarı için bildirim durumu config’e kaydedilir. Kopyalama geçici dizine yapılır, dosya boyutları doğrulanır ve ancak başarıdan sonra `ResourcePacks/<uuid>` konumuna alınır.

Preloader `0.2.2` başlıklarında Android SAF klasör seçimi doğrulanmadığı için kaynakta hayali `openDocument` API’si kullanılmamıştır. SAF desteği isteniyorsa, önce Java/Kotlin tarafında URI izin köprüsü ve kullanılan Preloader sürümündeki gerçek callback başlık üzerinde doğrulanmalıdır. Mevcut prototipte `sourceDirectory` yalnızca zaten erişilebilir gerçek dosya yolu içindir.

Dünyaya katılma veya Resource Pack indirme tamamlanması için doğrulanmış 1.26.66 callback/hook kullanılmıyor. `FileObserver`, signature veya native offset eklenmedi. Bu nedenle prototip yalnızca yetkili kaynak dizinindeki gözlemlenebilir paketleri işler.

## Termux/Android build

Termux üzerinde yalnızca host araçlarının kurulması yeterli değildir. Android NDK, CMake ve Ninja sürümleri kullanılabilir bir Android build ortamından sağlanmalıdır. Şablonda görülen başlangıç değerleri NDK `28.2.13676358`, Android API `28`, C++20 ve Preloader tag `0.2.2`’dir. Termux cihazında NDK ve host compiler yoksa derlemeyi PC veya ayrı bir build makinesinde çalıştırın.

```sh
pkg update
pkg install git cmake ninja clang python unzip

git clone https://github.com/QYCottage/levilauncher-android-mod-template.git resource-pack-saver
# Bu kaynak ağacındaki Resource Pack Saver dosyalarını klonlanan ağaca kopyalayın.

export ANDROID_HOME="$HOME/Android/Sdk"
export ANDROID_NDK_HOME="$ANDROID_HOME/ndk/28.2.13676358"
export PATH="$ANDROID_HOME/cmdline-tools/latest/bin:$ANDROID_HOME/platform-tools:$PATH"

cmake -S . -B build-config -G Ninja
cmake --build build-config --target levi_generate_config

cmake -S . -B build-arm64-v8a -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake" \
  -DANDROID_ABI=arm64-v8a \
  -DANDROID_PLATFORM=android-28 \
  -DANDROID_STL=c++_shared \
  -DLEVI_PACKAGE_CONFIG_DIR="$PWD/build-config/generated-config"
cmake --build build-arm64-v8a --target levi_package
```

Çıktı `build-arm64-v8a/resource_pack_saver-0.1.0-arm64-v8a.levipack` olmalıdır. Paketi LeviLauncher’ın belgelenmiş içe aktarma akışıyla yükleyin; cihazdaki sabit bir native-mod yolu varsaymayın.

## GitHub Actions

`.github/workflows/build.yml` yalnızca `arm64-v8a` için çalışır. Workflow Android API 28, NDK `28.2.13676358` ve Ninja kurar; ardından `.levipack` içeriğini, `minecraft_versions` değerini, ELF AArch64 mimarisini ve ZIP bütünlüğünü doğrular. Başarılı çalışmada `resource-pack-saver-arm64-levipack` artifact’i ve `SHA256SUMS` yüklenir. `v*` etiketi oluşturulursa aynı dosyalar GitHub Release asset’i olarak yayımlanır.

GitHub deposunda **Settings → Actions → General → Workflow permissions** bölümünde workflow’un release oluşturmasına izin verilmelidir. Etiketli release için `GITHUB_TOKEN` üzerinde `contents: write` yetkisi kullanılır. Pull request çalışmaları yalnızca doğrulama ve artifact üretimi içindir; hedef Minecraft 1.26.66 üzerinde cihaz smoke testi GitHub Actions tarafından otomatik yapılamaz.

## Test durumu

Bu sandbox’ta Android SDK/NDK, CMake ve Ninja bulunmadığı için APK veya `.levipack` üretimi yapılmadı. Gerçek doğrulama için hedef Minecraft APK’sının gerçek `versionName`, `versionCode`, ABI, imza ve Preloader signature kuralı ölçülmeli; ardından LeviLauncher üzerinde modun yüklenmesi, config oluşturması, aday paketi bir kez göstermesi, **Atla** sonrası dosya kopyalamaması, **Kopyala** sonrası bütünlük kontrolü ve aynı adayda tekrar bildirim göstermemesi test edilmelidir.

Ayrıntılı uyumluluk bulguları: `research/final-compatibility-report.md`.
