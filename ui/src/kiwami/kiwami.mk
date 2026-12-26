# banana-ui (kiwami): the fork's C libraries, vendored unchanged in src/kiwami/third_party/ (each folder's SHA256SUMS
# lists its files): the LZMA SDK's 7z decoder, for the games in a .7z (ra7z.cpp), and libchdr, for PlayStation .chd
# discs (rachd.cpp). rcheevos' hashing, for the RetroAchievements pages' game identification (rahash.cpp), is
# upstream's (third_party/rcheevos, RC_OBJ in the Makefile, linked by its rule). Included by the Makefile (its third
# kiwami: line), before banana-ui's rule reads SRC.
# Each file is compiled to <file>.kiwami.o with the C++ compiler's driver as C, as when Buildroot passed only CXX to
# banana-ui's build (buildroot/package/banana-ui/banana-ui.mk), and builds with make -B, so objects left by a host
# build in its copy are built again for the target, never linked. The objects go into SRC and are linked by the
# Makefile's own rule.
# Below them, banana-ui's own C++ sources are compiled here too, one file per call (KIWAMI_SERIAL=1: as upstream).
#   make kiwami-c      the objects alone, and upstream's rcheevos objects (rc-obj/<CC>/: kiwami/tests/units.sh links
#                      its unit test with them)
KIWAMI_TP = src/kiwami/third_party
KIWAMI_C = $(addprefix $(KIWAMI_TP)/lzma/,7zAlloc.c 7zArcIn.c 7zBuf.c 7zCrc.c 7zCrcOpt.c 7zDec.c 7zStream.c Bcj2.c Bra.c \
	Bra86.c BraIA64.c CpuArch.c Delta.c Lzma2Dec.c LzmaDec.c)
# libchdr with its own LZMA (its symbols renamed CHDR_*, so beside lzma/'s) and zstd's decompressor; zlib is the
# system's, which banana-ui links already
KIWAMI_C += $(addprefix $(KIWAMI_TP)/libchdr/,$(addprefix src/libchdr_,bitstream.c cdrom.c chd.c codec_avhuff.c codec_cdfl.c \
	codec_cdlz.c codec_cdzl.c codec_cdzs.c codec_flac.c codec_huff.c codec_lzma.c codec_zlib.c codec_zstd.c flac.c \
	huffman.c) deps/lzma-26.02/src/LzmaDec.c deps/zstd-1.5.7/zstddeclib.c)
KIWAMI_O = $(KIWAMI_C:.c=.kiwami.o)
# the target's flags without the C++ standard and the warnings (vendored code's own aren't the fork's to fix);
# CHDR_SYSTEM_ZLIB as rachd.cpp defines it
KIWAMI_CFLAGS = $(filter-out -std=% -W%,$(CXXFLAGS)) -std=gnu11 -w -DCHDR_SYSTEM_ZLIB

%.kiwami.o: %.c $(wildcard $(KIWAMI_TP)/*/*.h $(KIWAMI_TP)/*/*/*.h $(KIWAMI_TP)/*/*/*/*.h) src/kiwami/kiwami.mk
	$(CXX) -x c $(KIWAMI_CFLAGS) -c -o $@ $<

SRC += $(KIWAMI_O)

# the Game Boy Pokémon companion (GPL-3.0, PokeDaisy's: src/kiwami/gbpk/NOTICE), in its own folder, which the
# Makefile's src/kiwami/*.cpp doesn't reach; its headers make the one call build again, as src/kiwami/'s do
SRC += $(wildcard src/kiwami/gbpk/*.cpp)
banana-ui: $(wildcard src/kiwami/gbpk/*.h src/kiwami/gbpk/*.inc)
# the Aria of Sorrow companion (MIT), in its own folder too; its files take nothing from gbpk/
SRC += $(wildcard src/kiwami/aria/*.cpp)
banana-ui: $(wildcard src/kiwami/aria/*.h)

# banana-ui's own sources compiled one file per call, into src/kiwami/obj/ (each keeps its path: src/json.cpp and
# src/kiwami/json.cpp share a name), in parallel and each one kept by ccache; the Makefile's own rule then links the
# objects in SRC's order, the vendored libraries' among them where they were, and makes the binary its one g++ call
# makes, byte for byte (kiwami/tests/ui-objects.sh checks it). Each is compiled with that rule's command, -c and the
# header dependencies (-MMD -MP) added; g++ compiles a .c in it as C++, as the one call does. UI_FLAGS is defined
# after this file, so only recipes use it. An object is compiled again when its source, a header it includes or the
# command changes (src/kiwami/obj/flags, rewritten only then). Without a -j, make is given one job per CPU.
# KIWAMI_SERIAL=1 leaves it all out: the one call, as upstream builds it (in the image, an output configured with it).
KIWAMI_OBJ = src/kiwami/obj
ifneq ($(KIWAMI_SERIAL),1)
KIWAMI_UI_SRC := $(filter %.cpp %.c,$(SRC))
SRC := $(foreach s,$(SRC),$(if $(filter %.cpp %.c,$(s)),$(KIWAMI_OBJ)/$(s).o,$(s)))
KIWAMI_UI_CC = $(CXX) $(CXXFLAGS) $(UI_FLAGS) $(LDFLAGS)

$(KIWAMI_OBJ)/%.cpp.o: %.cpp $(KIWAMI_OBJ)/flags
	@mkdir -p $(@D)
	$(KIWAMI_UI_CC) -MMD -MP -c -o $@ $<
$(KIWAMI_OBJ)/%.c.o: %.c $(KIWAMI_OBJ)/flags
	@mkdir -p $(@D)
	$(KIWAMI_UI_CC) -MMD -MP -c -o $@ $<
$(KIWAMI_OBJ)/flags: FORCE
	@mkdir -p $(@D); echo '$(subst ','\'',$(KIWAMI_UI_CC))' | cmp -s - $@ || echo '$(subst ','\'',$(KIWAMI_UI_CC))' > $@
-include $(KIWAMI_UI_SRC:%=$(KIWAMI_OBJ)/%.d)

ifeq ($(filter -j% --jobserver%,$(MAKEFLAGS)),)
MAKEFLAGS += -j$(shell nproc)
endif
endif

kiwami-c: $(KIWAMI_O)
	@$(MAKE) --no-print-directory $(RC_OBJ)	# (RC_OBJ: defined after this file, so read in the recipe)
kiwami-clean:
	rm -f $(KIWAMI_O)
	rm -rf $(KIWAMI_OBJ)
clean: kiwami-clean
FORCE:
.PHONY: kiwami-c kiwami-clean FORCE
