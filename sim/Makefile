# Oberfläche des Touch-Displays ohne Gerät zeichnen und Knöpfe prüfen:
#   make ANSICHTEN=<Ordner mit *.json aus scripts/station-sim.js --touch --json>
LIB ?= ../.pio/libdeps/es3c40p
ANSICHTEN ?= ansichten
F := -O1 -g -DSIM -DLV_CONF_INCLUDE_SIMPLE -DLV_LVGL_H_INCLUDE_SIMPLE -I../src/touch -I$(LIB)/lvgl -I$(LIB)/ArduinoJson/src $(EXTRA)
C := $(shell find $(LIB)/lvgl/src -name '*.c') $(wildcard ../src/touch/*.c ../src/touch/fonts/*.c)
O := $(patsubst %.c,build/%.o,$(subst ../,,$(C)))
bilder: build/station-sim
	@rm -rf build/bilder && mkdir -p build/bilder
	./build/station-sim $(ANSICHTEN) build/bilder
build/station-sim: $(O) sim.cpp ../src/touch/oberflaeche.cpp ../src/touch/oberflaeche.h
	@c++ -std=gnu++17 $(F) sim.cpp ../src/touch/oberflaeche.cpp $(O) -o $@ -lm
build/%.o: ../%.c
	@mkdir -p $(dir $@)
	@cc -w $(F) -c $< -o $@
