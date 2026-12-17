CXX = g++
CXX_FLAGS = -O2 -Wall -Wextra -Iinclude

SRC = $(shell find -type f -name '*.cc')
O = $(SRC:.cc=.o)


engine: $(O)
	$(CXX) $(CXX_FLAGS) -o $@ $(O)

%.o: %.cc
	$(CXX) $(CXX_FLAGS) -o $@ -c $<

clean:
	find -type f -name '*.o' -delete
	rm -rf engine

run: engine
	./engine