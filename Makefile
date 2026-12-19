
CXXFLAGS = -std=c++20 -Wall -Wextra -Werror -pedantic -g -O3
CFLAGS = -std=c99 -Wall -Wextra -Werror -pedantic -g

main : main.cpp

.PHONY : run
run : main
	./main

.PHONY : clean
clean :
	rm -vrf main