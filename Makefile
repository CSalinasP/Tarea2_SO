CXX := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -pthread

SOURCES := main.cpp configuracion.cpp controles.cpp simulacion.cpp \
           hebras.cpp diagnostico.cpp verificador.cpp mediciones.cpp

rw: $(SOURCES) lectores_escritores.hpp
	$(CXX) $(CXXFLAGS) $(SOURCES) -o rw

E1_SOURCES := tests/e1_cond.cpp $(filter-out main.cpp,$(SOURCES))

rw_e1_cond: $(E1_SOURCES) lectores_escritores.hpp
	$(CXX) $(CXXFLAGS) -I. $(E1_SOURCES) -o $@

clean:
	rm -f rw rw_e1_cond

.PHONY: clean