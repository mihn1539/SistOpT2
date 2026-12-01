CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -pthread
SRCS = rw.cpp monitor_rw.cpp control_atomico_rw.cpp verificador.cpp
HDRS = control_rw.hpp monitor_rw.hpp control_atomico_rw.hpp verificador.hpp

all: rw

rw: $(SRCS) $(HDRS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $@

# ThreadSanitizer para buscar carreras de datos (no prueba ausencia de ellas).
tsan: rw-tsan

rw-tsan: $(SRCS) $(HDRS)
	$(CXX) $(CXXFLAGS) -g -fsanitize=thread $(SRCS) -o $@

# Prueba del verificador con trazas sintéticas (ejecutable separado).
test: test_verificador
	./test_verificador

test_verificador: test_verificador.cpp verificador.cpp verificador.hpp control_rw.hpp
	$(CXX) $(CXXFLAGS) -UNDEBUG test_verificador.cpp verificador.cpp -o $@

clean:
	rm -f rw rw-tsan test_verificador

.PHONY: all tsan test clean
