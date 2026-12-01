SYSTEMC_HOME ?= /usr/local/systemc-3.0.2
SPIKE_HOME   ?= /opt/spike

all: sc_spike

spike_bridge.o: spike_bridge.cpp spike_bridge.h
	g++ -O2 -std=c++17 -I$(SPIKE_HOME)/include -I$(SPIKE_HOME)/include/riscv -I$(SPIKE_HOME)/include/fesvr -c spike_bridge.cpp -o spike_bridge.o

sc_main.o: sc_main.cpp spike_bridge.h
	g++ -O2 -std=c++20 -I$(SYSTEMC_HOME)/include -c sc_main.cpp -o sc_main.o

sc_spike: sc_main.o spike_bridge.o
	g++ -O2 sc_main.o spike_bridge.o \
		-L$(SYSTEMC_HOME)/lib -L$(SYSTEMC_HOME)/lib64 -L$(SPIKE_HOME)/lib \
		-Wl,-rpath,$(SYSTEMC_HOME)/lib -Wl,-rpath,$(SYSTEMC_HOME)/lib64 -Wl,-rpath,$(SPIKE_HOME)/lib \
		-lsystemc -lriscv -lfesvr -ldisasm -lsoftfloat -lpthread -lboost_system -lboost_regex \
		-o sc_spike

clean:
	rm -f *.o sc_spike
