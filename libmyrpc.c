/************************************************************************/
/* Course:              Computer Science 402a                           */
/* Assignment:          Assignment 3- News Application, my_rpc		*/
/* Instructor:          Michael J. Katchabaw                            */
/* Submitted by:        Micheal J. Rayner, David Salinas  		*/
/* Student Number:      1793694, 251698                                 */
/* Due Date:            Tuesday Nov. 12th				*/
/************************************************************************/
#include "standard.h"
#include "common_sock.h"
#include "libmyrpc.h"

/****************************************************************/
/* THIS contains all the RPC library functions common to the	*/
/* client and the server.					*/
/****************************************************************/


/****************************************************************/
/* GLOBALS							*/
/****************************************************************/
static int server_sock = -1; /* no cennection at first 	*/
static int LISTENING   = -1; /* no listening at first	*/
static char     DNS_host[80]; /* DNS host address        */
static int      DNS_port;     /* DNS port number         */


/****************************************************************/
/* my_rpc_get_handle						*/
/*								*/
/* input: my_handle_t *						*/
/* ouput: int							*/
/*								*/
/*  Used by server. Creates the port number (socket) in which	*/
/* it will be listenring. Initializes socket.			*/
/* returns binding information by address and returns sucess or */
/* fail.							*/
/*								*/
/* called by: asn3_server_main					*/
/* calls: establish						*/
/*								*/
/* 0 = success; -1 = fail					*/
/****************************************************************/
int my_rpc_get_handle( my_handle_t *binding_handle)
{

 int	port;
 char	host[HOSTSIZE];
 
 
    port = 0;  

   if ( (server_sock = establish( host , &port)) < 0)
   {
      fprintf(stderr,"could not get handle\n");
      server_sock = -1;
      return(-1);
   }

#ifdef DEBUG
   fprintf(stderr,"server host name = %s, portnum = %d\n",host , port );
#endif
   
   strcpy(binding_handle->Name, host);
   binding_handle->Port = port;

  return(0);

}


/****************************************************************/
/* my_rpc_ns_export						*/
/*								*/
/* input: char * entryname, my_handle_t binding_handle		*/
/* output: int							*/
/*								*/
/* Used by the server to advertise its service. entryname	*/
/* is the name of the service (i.e. "News Server")		*/ 
/* The DNS host is contacted and the entryname along with	*/
/* binding information is sent to the name service. Returns	*/
/* success or fail.						*/
/*								*/
/* called by: asn3_server_main					*/
/* calls: resolve_my_dns, connect_to_service , read-write data	*/
/*                                                              */
/* 0 = success; -1 = fail                                       */
/****************************************************************/
int my_rpc_ns_export( char *entryname, my_handle_t binding_handle)
{
int	DNS_socket;
char	host[HOSTSIZE];
int	port;
char	command[CMDSIZE];
int	Response;

    if (resolve_my_dns(host, &port) < 0 )
    { fprintf(stderr,"Can't export service to dns, quitting\n");
      exit(1);
    }

#ifdef DEBUG
	fprintf(stderr,"retrived mydns host %s and port %d\n",host, port);
#endif

    if ( (DNS_socket = connect_to_service(host, port)) < 0)
    {
      fprintf(stderr,"can not connect to DNS\n");
      exit(1);
    }


    /* send request to add entry	      */
    bzero(command,3);
    strcpy(command, ADD_DNS_ENTRY  );
    write_data(DNS_socket, command, 2 );

    /* follow with entryname		      */
    write_int(DNS_socket, strlen(entryname));  // how many bytes
    write_data(DNS_socket, entryname, strlen(entryname));

    /* read 0 or -1			      */
    if ((Response = read_int(DNS_socket)) < 0)
    {
      fprintf(stderr,"entryname %s already exported\n", entryname);
      return(-1);
    }

    /* if 0 then send binding_handle	      */

    write_data(DNS_socket, &binding_handle, sizeof(my_handle_t));
    /* close socket;DNS will close connection */

    close(DNS_socket); 

    return(0);

}


/****************************************************************/
/* my_rpc_ns_import						*/
/* 								*/
/* input: char *entryname, my_handle_t *binding_handle		*/
/* output: int							*/
/*								*/
/*  For a given entry_name the binding information is returned	*/
/* for the service, if the service exists. The dns is contacted */
/* and the information is retreived. Returns success or fail.	*/
/*                                                              */
/* called by: salinas_client					*/
/* calls: resolve_my_dns, connect_to_service, read-write data	*/
/*								*/ 
/* 0 = success; -1 = fail                                       */
/****************************************************************/
int my_rpc_ns_import(char *entryname, my_handle_t *binding_handle)
{
int     DNS_socket;
char    host[HOSTSIZE];
int     port;
char    command[CMDSIZE];
int     Response;


    /* connect to DNS on well known host:port */

    if (resolve_my_dns(host, &port) < 0 )
    { fprintf(stderr,"Can't resolve dns service, quitting\n");
      exit(1);
    }

#ifdef DEBUG
        fprintf(stderr,"retrived mydns host %s and port %d\n",host, port);
#endif

    if ( (DNS_socket = connect_to_service(host, port)) < 0)
    {
      fprintf(stderr,"can not connect to DNS\n");
      exit(1);
    }


    /* send request to retrieve entry          */
    bzero(command,3);
    strcpy(command, GET_DNS_ENTRY );
    write_data(DNS_socket, command, 2 );

    /* follow with entryname                  */
    write_int(DNS_socket, strlen(entryname));  // how many bytes
    write_data(DNS_socket, entryname, strlen(entryname));

    /* read 0 or -1                           */
    if ((Response = read_int(DNS_socket)) < 0)
    {
      fprintf(stderr,"entryname %s does not exist\n", entryname);
      return(-1);
    }

    /* if 0 then read binding_handle          */

    read_data(DNS_socket, binding_handle, sizeof(my_handle_t));
    /* close socket;DNS will close connection */

    close(DNS_socket);

    return(0);


}



/****************************************************************/
/* my_rpc_ns_withdraw						*/
/*								*/
/* input: char *entry_name					*/
/* output: int							*/
/*								*/
/* The specified service is removed from the name server if it  */
/* exists. Returns success or fail				*/
/*                                                              */
/* called by: asn3_server_main					*/
/* calls: resolve_my_dns, connect_to_service, read-write data   */
/*								*/
/* 0 = success; -1 = fail                                       */
/****************************************************************/
int my_rpc_ns_withdraw( char *entry_name)
{
int     DNS_socket;
char    host[HOSTSIZE];
int     port;
char    command[CMDSIZE];
int     Response;
int	entry_length;


    /* connect to DNS on well known host:port */

    if (resolve_my_dns(host, &port) < 0 )
    { fprintf(stderr,"Can't resolve dns, quitting\n");
      exit(1);
    }

#ifdef DEBUG
        fprintf(stderr,"retrived mydns host %s and port %d\n",host, port);
#endif

    if ( (DNS_socket = connect_to_service(host, port)) < 0)
    {
      fprintf(stderr,"can not connect to DNS\n");
      exit(1);
    }


    /* send request to delete entry          */
    bzero(command,3);
    strcpy(command, DEL_DNS_ENTRY  );
    write_data(DNS_socket, command, 2 );

    /* follow with entryname                  */
    entry_length = strlen(entry_name);
    write_int(DNS_socket, entry_length );  // how many bytes
    write_data(DNS_socket, entry_name, entry_length );

    /* read 0 or -1                           */
    if ((Response = read_int(DNS_socket)) < 0)
    {
      fprintf(stderr,"entryname %s does not exist\n", entry_name);
      return(-1);
    }

#ifdef DEBUG
	fprintf(stderr,"Entry %s deleted\n",entry_name);
#endif

   /* close socket;DNS will close connection */

    close(DNS_socket);

    return(0);

}


/****************************************************************/
/* my_rpc_ns_listen						*/
/*								*/
/* input: int num_threads					*/
/* output: int							*/
/*								*/
/* This is called by the server after initialization.		*/
/* The server will listen for incoming calls. An thread is	*/
/* created to listen for the new connection. For each new 	*/
/* connection a thread is created to process the rpc request.	*/
/* The listen routine will run indefinatly until the LISTENING  */
/* variable indicate to the server to stop.			*/
/*                                                              */
/* called by: asn3_server_main					*/
/* calls: pthread_mutex_init, pthread_create			*/
/* 								*/
/* 0 = success; -1 = fail                                       */
/****************************************************************/
int my_rpc_ns_listen( int num_threads)
{
int		cnt;

    listen(server_sock , 5);
    
    if (LISTENING != -1)
       return(-1); /* already listening */

    LISTENING = 0; /* now listening 	*/

    for (cnt = 0 ; cnt < MAXTHREAD; cnt++)
    {
	thread_flag[cnt] = -1; // No threads running yet
    }

    pthread_mutex_init(&ConditionLock, attr);

    if ( pthread_create( &arbitrate_thread ,
                     pthread_attr_default,
                     (pthread_startroutine_t) arbitrate_thread_process,
		     (pthread_addr_t) NULL) != 0)
     {  fprintf(stderr,"error creating thread\n");
	exit(1);
     }




    while(LISTENING == 0)
    {
	sleep(1);

    }

    fprintf(stderr,"server stoped listening\n");
   return(0);
}

/****************************************************************/
/* arbitrate_thread_process					*/
/*								*/
/* input: none							*/
/* output: none							*/
/*								*/
/* This is the listening thread. It listens on the server's	*/
/* socket. For each new connection it spawns a thread. These	*/
/* threads in turn die when the processing has completed. This  */
/* function loops indefinatly and has to be canceled explicitly */
/* with the pthread_cancel routine.				*/
/*								*/
/* called by: my_rpc_ns_listen					*/
/* calls: server_process					*/
/****************************************************************/
void arbitrate_thread_process( void )
{
int             NewConnection;
ThreadArg       *NewThreadArg;
int             new_thread_indx;
int             cnt;


       while (1)
       {

 	if (( NewConnection = get_connection(server_sock)) < 0)
            { /* get a connection */
               if (errno == EINTR)
                perror("accept");               /* bad */
                exit(1);
            }
            /* we have new connection */

               
             new_thread_indx = -1;
             for ( cnt = 0; cnt < MAXTHREAD; cnt++)
             {
                 if (thread_flag[cnt] == -1)
                  {  new_thread_indx = cnt;
                     break;
                  }
             }

             if ( new_thread_indx >= 0)
             {
                NewThreadArg = ( ThreadArg *)calloc(1, sizeof(ThreadArg));

                NewThreadArg->NewConnection = NewConnection;
                NewThreadArg->thread_flag = new_thread_indx;
                thread_flag[ new_thread_indx ] = 0; // occupied.

                if (pthread_create( &new_thread[new_thread_indx] ,
                       pthread_attr_default,
                       (pthread_startroutine_t) server_process,
                       ( ThreadArg *) NewThreadArg) != 0)
	        { fprintf(stderr,"error creating thread\n");
	          exit(-1);
		}
	     }
  	}
}

/****************************************************************/
/* server_process						*/
/*								*/
/* input: ThreadArg *NewArgs					*/
/* output: none							*/
/*								*/
/*   This function is called for each new connection. A single	*/
/* thread is created and starts at the address of this function	*/
/* for each connection to the server. This proccess the clients */
/* request. The input has a flag indicating what thread it is	*/
/* running on and the socket identifier to communicate with	*/
/*								*/
/* called by: arbitrate_thread_process				*/
/* calls: HandleRequests					*/
/****************************************************************/
void server_process( ThreadArg *NewArgs)
{
char	command[3];
int  	Response;
int	NewConnection;
int	thread_indx;

	NewConnection = NewArgs->NewConnection;
	thread_indx   = NewArgs->thread_flag;  

	free(NewArgs);

         bzero(command,3);
         read_data(NewConnection, command, 2 );
        
         if (strcmp(command, PING) == 0)
         {
           if (my_rpc_is_server_listening( NULL, &Response ) != 0)
             Response = -1;

           write_int( NewConnection, Response);
         }
         else if (strcmp(command,STOP_LISTENING) == 0)
         {
            Response = my_rpc_stop_server_listening( NULL );
            write_int(NewConnection, Response);

         }
         else
         {
	   HandleRequests(command, NewConnection);
         }

         close(NewConnection);

         /* call server stub code */
         /* to handle rpc request */

 	thread_flag[ thread_indx ] = -1; // availible again
}


/****************************************************************/
/* my_rpc_stop_server_listening					*/
/*								*/
/* input: my_handle_t *binding_handle				*/
/* output: int							*/
/*								*/
/* This function is used by a client or a server to stop	*/
/* the server from listening on sepecified host:port		*/
/* Client sends binding information. A server can simply send 	*/
/* NULL for binding. If it is a client request then the server	*/
/* is contacted which in turn calls this function with NULL.	*/
/* This function will cancel the arbitation thread so no new 	*/
/* connections will be accepted. It then waits for each thread  */
/* to complete its processing by calling the pthread_join	*/
/* routine. Finaly it sets the LISTENING flag in order for	*/
/* the my_rpc_listen routine to return.				*/
/*								*/
/* called by: server_quit_thread or client			*/
/* calls: connect_to_service pthread_cancel pthread_join	*/
/*                                                              */
/* 0 = success; -1 = fail                                       */
/****************************************************************/
int my_rpc_stop_server_listening( my_handle_t *binding_handle )
{
int	SERV_socket;
char    command[CMDSIZE];
int     Response;
int	loop;
int	Cleanup;

  if (binding_handle == NULL)
  {


    if (LISTENING !=  -1)
    {   
	Cleanup = 0;
	/* cancel the arbitrate thread listening for new connections */
	if (pthread_cancel(arbitrate_thread) != 0)
	{  fprintf(stderr,"Error canceling arbitration thread\n");
	   Cleanup = -1;
	}

	/* wait for all the other threads to finish	*/
	for (loop = 0; loop < MAXTHREAD; loop++ )
	{
	  if (thread_flag[loop] == 0 )
	    if ( pthread_join( new_thread[loop], NULL ) != 0)
	      { fprintf(stderr,"error joining threads back\n");
	        Cleanup = -1;
	      }
	}
	/* no longer listening for connections or processing connections */

	if (Cleanup == 0)
	  fprintf(stderr,"All threads completed gracefully\n");

	LISTENING = -1;
        return(0);
    }
 
    return(-1); /* already not listening	*/
  }

  /* else we are client */

    /* rpc connect to my_handle_t 		*/
    if ((SERV_socket = connect_to_service( binding_handle->Name, binding_handle->Port)) < 0)
    {  fprintf(stderr,"Server is not listening already\n");
       return(-1);
    }
    
    /* send stop signal                         */   
    bzero(command,3);
    strcpy(command, STOP_LISTENING );
    write_data(SERV_socket, command, 2 );
    
    if ( (Response = read_int( SERV_socket )) < 0)
    {  fprintf(stderr," Server stop listening failed\n");
       close(SERV_socket);
       return(-1);
    }

    close(SERV_socket);
    return(0); 
    /* server will in tern call this function	*/

}


/****************************************************************/
/* my_rpc_is_server_listening					*/
/*								*/
/* input: my_handle_t *binding_handle, int *is_listening	*/
/* output: int							*/
/*								*/
/*  Called by either client or server. Client sends binding 	*/
/* information, server can send NULL. is_listening returns	*/
/* 1 if the server is listening, otherwise it returns 0.	*/
/*								*/
/* called by: client or server					*/
/* calls: connect_to_service					*/
/*								*/
/* 0 = success; -1 = fail                                       */
/****************************************************************/
int my_rpc_is_server_listening( my_handle_t *binding_handle, 
					int *is_listening)
{
int     SERV_socket;
char    command[CMDSIZE];
int     Response;


    if (binding_handle == NULL)
    { /* this is server	*/
     
     *is_listening = LISTENING;
     return(0);

    }
    
    /* we are client */

    /* rpc connect to my_handle_t               */
    if ((SERV_socket = connect_to_service( binding_handle->Name, binding_handle->Port)) < 0)
    {  fprintf(stderr,"Server is not listening already\n");
       *is_listening = -1; // obviously not
       return(0);
    }

    /* send listening signal                    */
    bzero(command,3);
    strcpy(command, PING );
    write_data(SERV_socket, command, 2 );

    if ( (Response = read_int( SERV_socket )) < 0)
    {  fprintf(stderr," Server listening failed\n");
       close(SERV_socket);
       return(-1);
    }

    *is_listening = 0;	// yup
    close(SERV_socket);
    
    return(0);

}



/****************************************************************/
/* resolve_my_dns						*/
/*								*/
/* input: char *host, int *port					*/
/* output: int							*/
/*								*/
/* 	refrences environment variable to get DNS host and port */
/* assumes *host is preallocated				*/
/* DNS_host abd DNS_port are global and retain their values	*/
/* between calls. host and port are returned by reference	*/
/*								*/
/* called by: my_rpc_import, my_rpc_export, my_rpc_withdraw	*/
/* calls: getenv						*/
/*								*/
/*   fail = -1, success = 0.					*/
/****************************************************************/
int resolve_my_dns( char *host, int *port)
{
char    	DNS_env[256];
int     	cnt = 0;
int     	env_length;
char    	tempChar;
static char     DNS_host[80]; /* DNS host address        */
static int      DNS_port;     /* DNS port number         */


    /* do we already have it */
    if (DNS_port)
    {
	strcpy(host, DNS_host);
	*port = DNS_port;
	return(0);		/* already in globals	*/
    }

    /* get dns address                        */
    DNS_env[0] = '\0';                     // set to NULL
    strcpy(DNS_env, getenv(MYDNS));     // get host string

    if (DNS_env == NULL)
    {
      fprintf(stderr,"Name Server environment variable %s not set\n"
                     "cannot resolve DNS! \n", MYDNS);
      return(-1);    // failed
    }

#ifdef DEBUG
      fprintf(stderr," %s is %s\n",MYDNS, DNS_env);
#endif

      env_length = strlen(DNS_env);
      cnt = 0;
      tempChar = DNS_env[cnt];

      while((tempChar != '_') && (cnt < env_length))
      {
        DNS_host[cnt++] = tempChar;
        tempChar = DNS_env[cnt];
      }
      DNS_host[cnt++] = '\0'; // terminate host string;

      DNS_port = (int)atoi(&DNS_env[cnt]);

#ifdef DEBUG
      fprintf(stderr,"host is %s, port is %d\n",DNS_host, DNS_port);
#endif

      strcpy(host, DNS_host);
      *port = DNS_port;

     return(0);
}


/****************************************************************/
/* connect_to_service						*/
/*								*/
/* input: char *hostname, int portnum				*/
/* output: int msgsock						*/
/*								*/
/* will make a stream TCP/IP connection to service		*/
/* used for both client connection and DNS connections  	*/
/* returns socket identifier.					*/
/*								*/
/* called by: my_rpc_stop_listening, my_rpc_is_serverlisening	*/
/*	      my_rpc_export, my_rpc_import, my_rpc_withdraw	*/
/*	      OpenSocket					*/
/* calls: gethostbyname, socket					*/
/*								*/
/* fail = -1, success = socketnum				*/
/****************************************************************/
int  connect_to_service( char *hostname, int portnum)
{
  struct sockaddr_in sa;
  struct hostent     *hp;
  int a, s;

  if ((hp= gethostbyname(hostname)) == NULL) { /* do we know the host's */
    errno= ECONNREFUSED;                       /* address? */
    return(-1);                                /* no */
  }

  memset(&sa,0,sizeof(sa));
  memcpy((char *)&sa.sin_addr,hp->h_addr,hp->h_length); /* set address */
  sa.sin_family= hp->h_addrtype;
  sa.sin_port= htons((u_short)portnum);

  if ((s= socket(hp->h_addrtype,SOCK_STREAM,0)) < 0)   /* get socket */
    return(-1);
  if (connect(s,&sa,sizeof sa) < 0) {                  /* connect */
    close(s);
    return(-1);
  }
  return(s);
}



/****************************************************************/
/* open_connection						*/
/*								*/
/* input: char *entryname, int *status				*/
/* output: int							*/
/*								*/
/* Used by clients exclusivly in each RPC call. gets binding	*/
/* information of DNS. Gets entry host and port for requested	*/
/* server. Connects to the server and returns socket		*/
/*								*/
/* called_by: all rpc client calls				*/
/* calls: my_rpc_ns_import, my_rpc_is_server_listening		*/
/*	  connect_to_service					*/
/*								*/
/* fail = -1, success = socketnum                               */
/****************************************************************/
int	OpenSocket( char *entryname, int *status)
{
my_handle_t 	binding;
int		socket;
int		is_listen;

   *status = 0;	// o.k.


   // get the binding to server.
   if (my_rpc_ns_import(entryname, &binding ) != 0)
   {
#ifdef DEBUG
      fprintf(stderr,"my_rpc_ns_import failed\n");
#endif

      *status = DNS_IMPORT;
      return(-1);
   }
   
   if (my_rpc_is_server_listening( &binding, &is_listen ) != 0)
   {	

#ifdef DEBUG
	fprintf(stderr,"my_rpc_is_server_listening failed\n");
#endif

        *status = SERVER_NO_LISTEN;
        return(-1);
   }

   if (is_listen != 0)
   { 

#ifdef DEBUG     
     fprintf(stderr,"server is not listening\n");
#endif

     *status = SERVER_NO_LISTEN;
     return(-1);	// server is not listening
   }
     

   if ((socket = connect_to_service( binding.Name, binding.Port)) < 0)
   {

#ifdef DEBUG
      fprintf(stderr,"Could not open connection to server %s\n", entryname);
#endif

      *status = CANT_CONNECT;

      return(-1);
   }

   return(socket);

}

/****************************************************************/
/* check_status							*/
/*								*/
/* input: int status						*/
/* output: int							*/
/*								*/
/*   This function will check a status code. print any error	*/
/* messages. It returns fail if the status indicates an error	*/
/* otherwise success.						*/
/*								*/
/* fail = -1, success = 0					*/
/****************************************************************/
int check_status( int status )
{
int	ok;

     ok = -1;
     switch( status )
     {

	case 0:  ok = 0;
		break;

	case DNS_IMPORT:
		fprintf(stderr,"Can't import server binding from dns\n");
		break;

	case SERVER_NO_LISTEN:
		fprintf(stderr,"ERROR:-server is not listening\n");
	        break;

	case CANT_CONNECT:
		fprintf(stderr,"ERROR:-can't connect to remost host\n");
		break;

	default: fprintf(stderr,"ERROR:-general error\n");
	  	 break;
     }

return (ok);
}


/****************************************************************/
/* InitializeTime						*/
/*								*/
/*  Initalize a time vector					*/
/****************************************************************/
void    InitializeTime( TVector *Vect)
{
int	loop;

	for (loop = 0; loop < NUMSERVER; loop++)
	  Vect->Vector[loop] = 0;
}

