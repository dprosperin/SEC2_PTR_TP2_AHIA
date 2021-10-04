all:
	g++ -c  -D XENOMAI -D_TICK_UNIT_=1000000000 -O0 -I ../../lib/hippo -I /usr/xenomai/lib -I /usr/xenomai/include/mercury -I /usr/xenomai/include -D_GNU_SOURCE -D_REENTRANT -D__MERCURY_ -I /usr/xenomai/include/alchemy -w XenoTuto.cpp
	g++ -o XenoTuto ./XenoTuto.o /usr/xenomai/lib/xenomai/bootstrap.o -ldl -Wl,--wrap=main -Wl,--dynamic-list=/usr/xenomai/lib/dynlist.ld -L /usr/xenomai/lib -lalchemy -lcopperplate -lmercury -lpthread -lrt -ldl -Wl,-R /usr/xenomai/lib -lopencv_core -lopencv_highgui -lopencv_imgproc -lopencv_videoio -lopencv_aruco -llttng-ust -ldl
	
	g++ -c  -D XENOMAI -D_TICK_UNIT_=1000000000 -O0 -I ../../lib/hippo -I /usr/xenomai/lib -I /usr/xenomai/include/mercury -I /usr/xenomai/include -D_GNU_SOURCE -D_REENTRANT -D__MERCURY_ -I /usr/xenomai/include/alchemy -w XenoTuto2.cpp
	g++ -o XenoTuto2 ./XenoTuto2.o /usr/xenomai/lib/xenomai/bootstrap.o -ldl -Wl,--wrap=main -Wl,--dynamic-list=/usr/xenomai/lib/dynlist.ld -L /usr/xenomai/lib -lalchemy -lcopperplate -lmercury -lpthread -lrt -ldl -Wl,-R /usr/xenomai/lib -lopencv_core -lopencv_highgui -lopencv_imgproc -lopencv_videoio -lopencv_aruco -llttng-ust -ldl
	
	g++ -c client.cpp
	g++ -o client ./client.o
	rm *.o

