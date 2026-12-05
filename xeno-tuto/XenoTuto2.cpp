#include <iostream>
#include <unistd.h>

#include <sys/mman.h>
#include<sys/socket.h>
#include<arpa/inet.h>	//inet_addr

#include <alchemy/task.h>
#include <alchemy/mutex.h>
#include <alchemy/sem.h>
#include <alchemy/event.h>

using namespace std;

#define EVT_DATA_RECEIVED (1 << 0)

/* Declaration des structures de tâches, mutex, sémaphore, etc. */
static RT_TASK task21;
static RT_TASK task22;
static RT_EVENT evt;

void server(void *arg);
void print_cat(void *arg);

int main(int argc, char **argv) {    
    // Réservation de la mémoire pour éviter le swap mémoire
    mlockall(MCL_CURRENT | MCL_FUTURE);

    cout<<"#################################"<<endl;
    cout<<"#          XENO TUTO 2          #"<<endl;
    cout<<"#################################"<<endl;

    /* -------- Creation des taches --------
      rt_task_create : https://doc.xenomai.org/v3/html/xeno3prm/group__alchemy__task.html#ga03387550693c21d0223f739570ccd992
    */
	int err;

	if (err = rt_task_create(&task21, "task21", 0, 10, 0))
	{
		cerr << "Error task create: " << strerror(-err) << endl << flush;
        exit(EXIT_FAILURE);
	}

	if (err = rt_task_create(&task22, "task22", 0, 10, 0))
	{
		cerr << "Error task create: " << strerror(-err) << endl << flush;
        exit(EXIT_FAILURE);
	}

	/* ---- Création des events ----- */

	if (err = rt_event_create(&evt, "evt", 0, EV_PRIO))
	{
		cerr << "Error event create: " << strerror(-err) << endl;
		exit(EXIT_FAILURE);
	} 

	/** -------- Creation des mutex -------- 
    rt_mutex_create :	https://doc.xenomai.org/v3/html/xeno3prm/group__alchemy__mutex.html#gac89c13a781e4636acf9e66f02d9feb83
  	*/

  	/** -------- creation semaphore -------- 
    rt_sem_create	: https://doc.xenomai.org/v3/html/xeno3prm/group__alchemy__sem.html#gaba36e3ac8972ea74feb60640e58d1ceb
  	*/

	/** -------- Demarrage des tâches -------- 
  	rt_task_start	: https://doc.xenomai.org/v3/html/xeno3prm/group__alchemy__task.html#ga3ee3863a29497e2181d49d5b3ecfd855
	*/
	if (err = rt_task_start(&task21, &server, 0))
	{
 	   cerr << "Error task start: " << strerror(-err) << endl << flush;
       exit(EXIT_FAILURE);
	}

	if (err = rt_task_start(&task22, &print_cat, 0))
	{
 	   cerr << "Error task start: " << strerror(-err) << endl << flush;
       exit(EXIT_FAILURE);
	}

    pause();

    return 0;
}

void server(void *arg){  
  int socket_desc , client_sock , c , read_size;
	struct sockaddr_in server , client;
	char client_message[2000];
	
	//Create socket
	socket_desc = socket(AF_INET , SOCK_STREAM , 0);
	if (socket_desc == -1)
	{
		printf("Could not create socket");
	}
	cout <<"Socket created" << endl;
	
	//Prepare the sockaddr_in structure
	server.sin_family = AF_INET;
	server.sin_addr.s_addr = INADDR_ANY;
	server.sin_port = htons( 8888 );
	
	if( bind(socket_desc,(struct sockaddr *)&server , sizeof(server)) < 0)
	{
		perror("bind failed. Error");
	}
	cout << "bind done" << endl; 
	listen(socket_desc , 3);
	
	//Accept and incoming connection
	cout << "Waiting for incoming connections..." << endl;
	c = sizeof(struct sockaddr_in);
	
	//accept connection from an incoming client
	client_sock = accept(socket_desc, (struct sockaddr *)&client, (socklen_t*)&c);
	if (client_sock < 0)
	{
		perror("accept failed");
	}
	cout << "Connection accepted" << endl;
	
	//Receive a message from client
	while( (read_size = recv(client_sock , client_message , 2000 , 0)) > 0 )
	{
    	if (client_message[0] == '1'){
			rt_event_signal(&evt, EVT_DATA_RECEIVED);
			cout << "Received 1" << endl;
    	} else {
			cout << "Received pas 1" << endl;
		}

		//Send the message back to client
		write(client_sock , "ack" , 3*sizeof(char));
	}
	
	if(read_size == 0)
	{
		cout << "Client disconnected" << endl;
		fflush(stdout);
	}
	else if(read_size == -1)
	{
		perror("recv failed");
	}
}

void print_cat(void *arg){
	unsigned int got;

	for (;;) 
	{
		int ret = rt_event_wait(&evt, EVT_DATA_RECEIVED,
								&got, EV_ANY, TM_INFINITE);

		if (ret < 0)
			break;

		rt_event_clear(&evt, got, NULL);
		
		if (got & EVT_DATA_RECEIVED)
		{
			cout << "    |\__/,|   (`\ " << endl;
    		cout << "  _.|o o  |_   ) )" << endl;
    		cout << "-(((---(((--------" << endl;
		}
	}

}