DEFINES =WIDGET_HAVE_FLASHROM
DEFINES+=NO_HDMI_OUTPUT

EXTRA_SRCDIR+=src/flashrom src/params src/nohdmi

EXTRA_INCLUDES+=../lib-board/include ../lib-flashcode/include ../lib-dmx/include ../lib-rdm/include
