# Run from the project root with make -f platforms/3ds/Makefile
OUT := build/ctr
DSP := $(OUT)/OpenDSP/library
CTR := $(DEVKITPRO)/libctru
CXX := $(DEVKITARM)/bin/arm-none-eabi-g++
ARCH := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mfpu=vfp -mtp=soft
FLAGS := $(ARCH) -std=gnu++17 -O2 -ffunction-sections -fdata-sections -fwrapv -Wno-psabi \
         -D__3DS__ -DARM11 -DSHIN_STREAM_ARCHIVE -DSHIN_HANDHELD -Isrc -isystem $(CTR)/include
GAME := $(filter-out src/game/verify_%,$(wildcard src/game/*.cpp))
OBJECTS := $(patsubst src/game/%.cpp,$(OUT)/%.o,$(GAME)) $(OUT)/main.o
$(OBJECTS): platforms/3ds/Makefile
.DEFAULT_GOAL := package

.PHONY: package core
package: $(OUT)/SHIN.elf $(OUT)/SHIN.smdh
	3dsxtool $< $(OUT)/SHIN.3dsx --smdh=$(OUT)/SHIN.smdh --romfs=$(OUT)/romfs
core: $(filter-out $(OUT)/main.o,$(OBJECTS))

$(OUT)/%.o: src/game/%.cpp
	$(CXX) $(FLAGS) -MMD -MP -c $< -o $@
$(OUT)/main.o: FLAGS += -I$(DSP)/include
$(OUT)/main.o: platforms/3ds/main.cpp
	$(CXX) $(FLAGS) -MMD -MP -c $< -o $@
$(DSP)/lib/libopendsp.a:
	$(MAKE) -C $(DSP)
$(OUT)/SHIN.elf: $(OBJECTS) $(DSP)/lib/libopendsp.a
	$(CXX) $(ARCH) -specs=3dsx.specs -Wl,--gc-sections,-Map,$(OUT)/SHIN.map $^ -L$(CTR)/lib -lctru -lm -o $@
$(OUT)/SHIN.smdh: $(OUT)/icon.png platforms/3ds/Makefile
	smdhtool --create "SHIN Rebuild" "SHIN Rebuild 0.3.36 - Nintendo 3DS" "LiBaichuan" $< $@
-include $(OBJECTS:.o=.d)
