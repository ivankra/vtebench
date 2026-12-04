vtebench: vtebench.c
	cc -O2 -o vtebench vtebench.c -lz -lm

clean:
	rm -f vtebench
