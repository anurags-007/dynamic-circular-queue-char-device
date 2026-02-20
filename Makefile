obj-m += queue_driver.o

all:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) modules
	gcc configurator.c -o configurator
	gcc filler.c -o filler
	gcc reader.c -o reader

clean:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) clean
	rm -f configurator filler reader
