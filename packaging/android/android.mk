ANDROID_NDK_VERSION = 27.3.13750724
ANDROID_PLATFORM = android-35
ANDROID_BUILD_TOOLS_VERSION = 35.0.1
ANDROID_MINIMUM_API = 26
ANDROID_TARGET_API = 34
ANDROID_PAGE_BYTES = 16384
ANDROID_MAIN_STACK_BYTES = 8388608
ANDROID_ABI = arm64-v8a
ANDROID_HOME ?= $(firstword $(wildcard $(HOME)/Library/Android/sdk $(HOME)/Android/Sdk))
ANDROID_NDK = $(ANDROID_HOME)/ndk/$(ANDROID_NDK_VERSION)
ANDROID_BUILD_TOOLS = $(ANDROID_HOME)/build-tools/$(ANDROID_BUILD_TOOLS_VERSION)
ANDROID_JAR = $(ANDROID_HOME)/platforms/$(ANDROID_PLATFORM)/android.jar
ANDROID_TOOLCHAIN = $(firstword $(wildcard $(ANDROID_NDK)/toolchains/llvm/prebuilt/*/bin))
ANDROID_CC = $(ANDROID_TOOLCHAIN)/aarch64-linux-android$(ANDROID_MINIMUM_API)-clang
HOMEBREW_JAVA_HOME = $(firstword $(wildcard /opt/homebrew/opt/openjdk@21/libexec/openjdk.jdk/Contents/Home))
ANDROID_JAVA_HOME ?= $(or $(JAVA_HOME),$(HOMEBREW_JAVA_HOME))
ANDROID_JAVA_ENV = JAVA_HOME="$(ANDROID_JAVA_HOME)" PATH="$(ANDROID_JAVA_HOME)/bin:$$PATH"

ANDROID_DIR = build/android
ANDROID_RAYLIB_PATCH = packaging/android/raylib-$(WEB_RAYLIB_VERSION).patch
ANDROID_RAYLIB_PATCH_ID := $(firstword $(shell cksum packaging/android/raylib-$(WEB_RAYLIB_VERSION).patch))
ANDROID_RAYLIB_SRC = build/raylib-$(WEB_RAYLIB_VERSION)-android-$(ANDROID_RAYLIB_PATCH_ID)
ANDROID_RAYLIB_STAMP = $(ANDROID_RAYLIB_SRC)/.patched
ANDROID_RAYLIB_OBJECTS = $(patsubst %,$(ANDROID_DIR)/raylib/%.o,rcore rshapes rtextures rtext utils rmodels raudio)
ANDROID_GLUE_SRC = $(ANDROID_NDK)/sources/android/native_app_glue
ANDROID_GLUE = $(ANDROID_DIR)/glue/android_native_app_glue
ANDROID_SYMBOLS = $(ANDROID_DIR)/libhoda.so
ANDROID_LIB = $(ANDROID_DIR)/apk/lib/$(ANDROID_ABI)/libhoda.so
ANDROID_MANIFEST = packaging/android/AndroidManifest.xml
ANDROID_RESOURCES = $(wildcard packaging/android/res/*/*)
ANDROID_JAVA = $(wildcard packaging/android/java/com/hodareborn/client/*.java)
ANDROID_ALIGNED_APK = $(ANDROID_DIR)/aligned.apk
ANDROID_APK = $(ANDROID_DIR)/Heroes-of-Dragon-Age-android-arm64.apk

ANDROID_RELEASE ?=
ANDROID_RELEASE_KEY ?=
ANDROID_RELEASE_CERTIFICATE = packaging/android/release-certificate.pem
ANDROID_DEBUG_KEYSTORE = $(ANDROID_DIR)/debug.keystore
ANDROID_BAKED = $(ANDROID_DIR)/baked.txt
ANDROID_BAKED_TEXT = $(CONTENT_URL) $(SERVER_URL) $(CLIENT_VERSION) $(if $(ANDROID_RELEASE),release,debug)

ANDROID_CFLAGS = -Wall -O2 -g -std=c99 -fPIC -ffp-contract=off -D_DEFAULT_SOURCE -I$(ANDROID_RAYLIB_SRC)/src \
	-I$(ANDROID_GLUE_SRC) -DHOD_CONTENT_URL='"$(CONTENT_URL)"' -DHOD_SERVER_URL='"$(SERVER_URL)"' \
	-DHOD_VERSION='"$(CLIENT_VERSION)"' -Wframe-larger-than=$(STACK_FRAME_LIMIT) -Werror=frame-larger-than \
	$(EXTRA_CFLAGS)
ANDROID_RAYLIB_CFLAGS = -O2 -fPIC -std=gnu99 -D_GNU_SOURCE -DPLATFORM_ANDROID -DGRAPHICS_API_OPENGL_ES3 \
	-Wno-missing-braces -Werror=implicit-function-declaration -I$(ANDROID_GLUE_SRC)
ANDROID_LDFLAGS = -shared -Wl,-soname,libhoda.so -Wl,--no-undefined -Wl,-z,max-page-size=$(ANDROID_PAGE_BYTES) \
	-u ANativeActivity_onCreate -llog -landroid -lEGL -lGLESv3 -lOpenSLES -lm -ldl

$(ANDROID_RAYLIB_STAMP): $(ANDROID_RAYLIB_PATCH)
	test -d "$(ANDROID_RAYLIB_SRC)" || git clone --quiet --depth 1 --branch $(WEB_RAYLIB_VERSION) $(WEB_RAYLIB_REPO) "$(ANDROID_RAYLIB_SRC)"
	test -f "$@" || git -C "$(ANDROID_RAYLIB_SRC)" apply "$(CURDIR)/$(ANDROID_RAYLIB_PATCH)"
	touch "$@"

$(ANDROID_DIR)/raylib/%.o: $(ANDROID_RAYLIB_STAMP) packaging/android/android.mk
	mkdir -p "$(dir $@)"
	$(ANDROID_CC) $(ANDROID_RAYLIB_CFLAGS) -c "$(ANDROID_RAYLIB_SRC)/src/$*.c" -o "$@"

$(ANDROID_GLUE).c: $(ANDROID_GLUE_SRC)/android_native_app_glue.c packaging/android/android.mk
	mkdir -p "$(dir $@)"
	sed 's/pthread_attr_init(&attr);/pthread_attr_init(\&attr); pthread_attr_setstacksize(\&attr, $(ANDROID_MAIN_STACK_BYTES));/' "$<" > "$@"
	grep -q pthread_attr_setstacksize "$@"

$(ANDROID_GLUE).o: $(ANDROID_GLUE).c
	$(ANDROID_CC) -O2 -fPIC -I"$(ANDROID_GLUE_SRC)" -c "$<" -o "$@"

$(ANDROID_BAKED): FORCE
	mkdir -p "$(dir $@)"
	echo "$(ANDROID_BAKED_TEXT)" | cmp -s - "$@" || echo "$(ANDROID_BAKED_TEXT)" > "$@"

$(ANDROID_SYMBOLS): $(DEPS) $(ANDROID_RAYLIB_OBJECTS) $(ANDROID_GLUE).o $(ANDROID_BAKED) packaging/android/android.mk
	$(ANDROID_CC) $(ANDROID_CFLAGS) $(SRC) $(ANDROID_RAYLIB_OBJECTS) $(ANDROID_GLUE).o -o "$@" $(ANDROID_LDFLAGS)

$(ANDROID_LIB): $(ANDROID_SYMBOLS)
	mkdir -p "$(dir $@)"
	"$(ANDROID_TOOLCHAIN)/llvm-strip" --strip-unneeded "$<" -o "$@"

$(ANDROID_DEBUG_KEYSTORE):
	mkdir -p "$(dir $@)"
	$(ANDROID_JAVA_ENV) keytool -genkeypair -keystore "$@" -storepass android -keypass android -alias hoda \
		-keyalg RSA -keysize 2048 -validity 10000 -dname "CN=HoDA debug build"

$(ANDROID_ALIGNED_APK): $(ANDROID_LIB) $(ANDROID_MANIFEST) $(ANDROID_RESOURCES) $(ANDROID_JAVA) \
		tools/android_version.py packaging/android/android.mk
	mkdir -p "$(ANDROID_DIR)/java" "$(ANDROID_DIR)/classes"
	"$(ANDROID_BUILD_TOOLS)/aapt2" compile --dir packaging/android/res -o "$(ANDROID_DIR)/resources.zip"
	"$(ANDROID_BUILD_TOOLS)/aapt2" link -I "$(ANDROID_JAR)" --manifest "$(ANDROID_MANIFEST)" \
		--min-sdk-version $(ANDROID_MINIMUM_API) --target-sdk-version $(ANDROID_TARGET_API) \
		--version-name "$(CLIENT_VERSION)" --version-code "$$(python3 tools/android_version.py "$(CLIENT_VERSION)")" \
		$(if $(ANDROID_RELEASE),,--debug-mode) --java "$(ANDROID_DIR)/java" -o "$(ANDROID_DIR)/unsigned.apk" \
		"$(ANDROID_DIR)/resources.zip"
	$(ANDROID_JAVA_ENV) javac -Xlint:-options -source 11 -target 11 -classpath "$(ANDROID_JAR)" \
		-d "$(ANDROID_DIR)/classes" $(ANDROID_JAVA) "$(ANDROID_DIR)/java/com/hodareborn/client/R.java"
	$(ANDROID_JAVA_ENV) "$(ANDROID_BUILD_TOOLS)/d8" --release --min-api $(ANDROID_MINIMUM_API) --lib "$(ANDROID_JAR)" \
		--output "$(ANDROID_DIR)/apk" "$(ANDROID_DIR)"/classes/com/hodareborn/client/*.class
	cd "$(ANDROID_DIR)/apk" && zip -q ../unsigned.apk classes.dex
	cd "$(ANDROID_DIR)/apk" && zip -q -0 ../unsigned.apk lib/$(ANDROID_ABI)/libhoda.so
	"$(ANDROID_BUILD_TOOLS)/zipalign" -f -P 16 4 "$(ANDROID_DIR)/unsigned.apk" "$@"

ifeq ($(ANDROID_RELEASE),)
$(ANDROID_APK): $(ANDROID_ALIGNED_APK) $(ANDROID_DEBUG_KEYSTORE)
	$(ANDROID_JAVA_ENV) "$(ANDROID_BUILD_TOOLS)/apksigner" sign --ks "$(ANDROID_DEBUG_KEYSTORE)" --ks-pass pass:android \
		--v4-signing-enabled false --out "$@" "$<"
else
$(ANDROID_APK): $(ANDROID_ALIGNED_APK) $(ANDROID_RELEASE_CERTIFICATE) tools/sign_android_release.py
	$(ANDROID_JAVA_ENV) python3 tools/sign_android_release.py --release-key "$(ANDROID_RELEASE_KEY)" \
		--certificate "$(ANDROID_RELEASE_CERTIFICATE)" --apksigner "$(ANDROID_BUILD_TOOLS)/apksigner" \
		--app "$<" --out "$@"
	$(ANDROID_JAVA_ENV) "$(ANDROID_BUILD_TOOLS)/apksigner" verify --print-certs "$@"
endif

android: $(ANDROID_APK)

android-unsigned: $(ANDROID_ALIGNED_APK)

android-sdk-packages:
	@echo "ndk;$(ANDROID_NDK_VERSION)" "build-tools;$(ANDROID_BUILD_TOOLS_VERSION)" "platforms;$(ANDROID_PLATFORM)"

.PHONY: android android-unsigned android-sdk-packages
