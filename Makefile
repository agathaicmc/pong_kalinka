all:
	g++ pong.cpp -o pong -lraylib -lm -pthread -ldl -lrt -lX11

run:
	./pong

clean:
	rm pong