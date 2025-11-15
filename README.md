# Proxy-Server

proxyServer.c - file that implements a proxy and caches files to reuse the program handles the request and tries to find them on the system if found returns the file if not sends a request to that server to get requested response

threadpool.c file that implements a pool full of threads ready to dispatch functions waiting in a queue 

to compile using c enter command gcc -o proxyServer proxyServer.c threadpool.c -lpthread

then when running it type ./proxyServer <port> <pool-size> <max number of requests> <filterpath>

you should send only GET requests
