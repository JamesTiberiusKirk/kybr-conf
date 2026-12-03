# Host client:  make install | uninstall | clean
# Firmware:     make charybdis | corne                    (Docker build)
#               make charybdis-flash-right | -left | -both  (same for corne-flash-*)
# Bluetooth:    make bt-forget-charybdis, clear the slot on the keyboard, make bt-pair-charybdis
#               (same with -corne)

BINDIR ?= $(HOME)/.local/bin
MAC_charybdis ?= FF:CF:AC:8A:3D:AE
MAC_corne     ?= D2:7A:43:BC:9C:75

.PHONY: all install uninstall clean cornd cornectl charybdis corne

all: cornd cornectl

cornd:
	cd host && go install ./cmd/cornd/

cornectl:
	cd host && go install ./cmd/cornectl/

install: cornd cornectl

uninstall:
	rm -f $(BINDIR)/cornd $(BINDIR)/cornectl

clean:
	rm -f host/cmd/cornd/cornd host/cmd/cornectl/cornectl

charybdis:
	cd charybdis && ./build.sh

corne:
	cd corne && ./build

charybdis-flash-%:
	cd charybdis && ./flash $*

corne-flash-%:
	cd corne && ./flash $*

# After a firmware change that touches a Bluetooth service: forget, clear the slot on the
# keyboard (Charybdis: hold Media thumb, double-tap Tab), then pair.
bt-forget-%:
	-bluetoothctl remove $(MAC_$*)

bt-pair-%:
	bluetoothctl --timeout 10 scan on
	bluetoothctl pair $(MAC_$*)
	bluetoothctl trust $(MAC_$*)
	bluetoothctl connect $(MAC_$*)
