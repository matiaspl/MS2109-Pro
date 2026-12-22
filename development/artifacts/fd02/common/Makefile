SDCC ?= sdcc
EXPECTED_SDCC_VERSION := 4.6.0
BUILD := build
SOURCES := overlay_entry.c irq_entry.c overlay_entry_impl.c irq_callback.c overlay_callback.c profile.c normal_dispatch.c procamp_sync.c rom_services.c video_runtime.c factory_edid.c
HEADERS := $(wildcard *.h)
OBJECTS := $(SOURCES:%.c=$(BUILD)/%.rel)
TARGET := $(BUILD)/ms2109-source.ihx
RAW_CODE := $(BUILD)/ms2109-source-code.bin
EEPROM_IMAGE := $(BUILD)/ms2109-source-eeprom.bin

SDCC_FLAGS := -mmcs51 --model-small --std-sdcc11 --opt-code-size --constseg CSEG

.PHONY: all image check-toolchain clean
all: image

image: check-toolchain $(EEPROM_IMAGE)

check-toolchain:
	@actual="$$($(SDCC) --version | sed -n '1s/.*TD- \([0-9][0-9.]*\).*/\1/p')"; \
	if [ "$$actual" != "$(EXPECTED_SDCC_VERSION)" ]; then \
		printf 'Expected SDCC %s, found %s\n' "$(EXPECTED_SDCC_VERSION)" "$$actual" >&2; \
		exit 1; \
	fi

$(BUILD):
	mkdir -p $@

$(BUILD)/%.rel: %.c $(HEADERS) Makefile | $(BUILD)
	$(SDCC) $(SDCC_FLAGS) -c $< -o $@

$(BUILD)/overlay_entry.rel: overlay_entry.c Makefile | $(BUILD)
	$(SDCC) $(SDCC_FLAGS) --codeseg HOOK00 -c $< -o $@

$(BUILD)/irq_entry.rel: irq_entry.c Makefile | $(BUILD)
	$(SDCC) $(SDCC_FLAGS) --codeseg HOOK20 -c $< -o $@

$(TARGET): $(OBJECTS) Makefile
	# Fixed callback stubs occupy CC00 and CC20; C starts after CC20 at CC80.
	$(SDCC) $(SDCC_FLAGS) --code-loc 0xCC00 \
		-Wl-bHOOK00=0xCC00 -Wl-bHOOK20=0xCC20 -Wl-bCSEG=0xCC80 -o $@ $(OBJECTS)

$(RAW_CODE): $(TARGET) tools/ihx_to_raw.py
	python3 tools/ihx_to_raw.py $(TARGET) $@

$(EEPROM_IMAGE): $(RAW_CODE) config/board.json tools/pack_eeprom.py
	rm -f $@.tmp
	python3 tools/pack_eeprom.py --code $(RAW_CODE) --output $@.tmp
	python3 tools/pack_eeprom.py --verify $@.tmp
	mv $@.tmp $@

clean:
	rm -rf $(BUILD)
