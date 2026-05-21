PLUGIN = systemload-enhanced

CFLAGS := $(shell pkg-config --cflags gtk+-3.0 libxfce4panel-2.0)
LIBS := $(shell pkg-config --libs gtk+-3.0 libxfce4panel-2.0)

NVML_CFLAGS ?= -I/opt/cuda/targets/x86_64-linux/include/ -I/usr/include/nvidia/ -I/usr/include/

build:
	gcc -shared -fPIC \
		-o lib$(PLUGIN).so \
		plugin.c \
		$(NVML_CFLAGS) \
		-lnvidia-ml \
		$(CFLAGS) \
		$(LIBS)

install:
	mkdir -p ~/.local/lib/xfce4/panel/plugins
	mkdir -p ~/.local/share/xfce4/panel/plugins

	cp lib$(PLUGIN).so \
		~/.local/lib/xfce4/panel/plugins/

	cp $(PLUGIN).desktop \
		~/.local/share/xfce4/panel/plugins/
