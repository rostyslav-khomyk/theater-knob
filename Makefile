ESPHOME_VER ?= 2026.12.2
ESPHOME_CMD := env -u IDF_PATH -u IDF_PYTHON_ENV_PATH ESPHOME_BUILD_PATH=build-standby uvx --python 3.12 esphome@$(ESPHOME_VER)

.PHONY: all art test preview compile ota standby clean

all: art test compile

art:
	mkdir -p art/generated src
	node art/build.mjs

test:
	mkdir -p art/generated
	clang++ -std=c++17 -Wall -fsanitize=address,undefined art/check.cpp -o art/generated/check
	./art/generated/check

preview: test
	magick -size 360x360 -depth 16 -endian MSB rgb565:art/generated/screens.bin art/generated/face.png
	node art/preview.mjs

compile:
	$(ESPHOME_CMD) compile theater.yaml

ota:
	$(ESPHOME_CMD) run theater.yaml

standby:
	idf.py -C standby -B "$(CURDIR)/.esphome/standby-idf" -D SDKCONFIG="$(CURDIR)/.esphome/standby-sdkconfig" -D IDF_TARGET=esp32 app

clean:
	rm -rf art/generated .esphome/build-standby
