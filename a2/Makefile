sources = $(wildcard *.cpp)
objects = $(addsuffix .o, $(basename $(sources)))
flags = -std=c++11
target = main.out

.INTERMEDIATE: $(objects)

$(target) : $(objects)
	g++ -o $(target) $(objects)
	
%.o : %.cpp
	g++ -c $(flags) $< -o $@

clean :
	rm $(target)