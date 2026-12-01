obj-m += fila.o

KDIR := /lib/modules/$(shell uname -r)/build
PWD := $(shell pwd)

.PHONY: all modulo cliente clean

all: modulo cliente

modulo:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

cliente:
	gcc -Wall -Wextra -O2 cliente.c -o cliente

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
	rm -f cliente