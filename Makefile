.PHONY: clean

book: src/main.cpp
	g++ -Wall -Wextra -o book src/main.cpp -std=c++17

clean:
	rm -f book
