/************************************************************************/
/* Course: 		Computer Science 402a				*/
/* Assignment:		Assignment 1- Client-Server News application	*/
/* Instructor:		Michael J. Katchabaw				*/
/* Submitted by:	Micheal J. Rayner				*/
/* Student Number:	1793694						*/
/* Due Date:		Tuesday Nov 12th				*/
/************************************************************************/

#include "standard.h"
#include "common_sock.h"
#include "libmyrpc.h"

// STRUCTS
typedef struct entrylist_struct{
	char		entryname[ENTRYSIZE];
	my_handle_t 	handle;
	} entrylist_struct;

typedef struct entrylist {
	int		  numentry;
	entrylist_struct  *entry;
	} entrylist;

entrylist	*DNS_list;	



// PROTO TYPES
void 	init_dns_list( void );
void 	destroy_dns_list( void );
int 	dns_lookup( char *entry_name, my_handle_t *new_bind);
int  	add_dns_entry( char *entry_name, my_handle_t new_bind );
int	dns_remove( char *entry_name );



/****************************************************************/
/* Function: Main routine of DNS_server.			*/
/* 								*/
/* Input - None							*/
/* Output - None						*/
/*								*/
/* This dns server will eatablish a socket connection that it	*/
/* will listen on for new connections. One connection is	*/
/* processed at a time. Three operations are supported by	*/
/* the dns server. Adding binding information, Retreiving	*/
/* binding information, and Withdrawing binding information	*/
/* Bindings are stored along with a provided entryname in	*/
/* a simple linked list.					*/
/*								*/
/* called by- none						*/
/* calls: init_dns_list, process_dns_requests			*/
/****************************************************************/
main()
{ int 		sock, msgsock;		// socket identifiers
  int		rval;			// return value
  char		host[HOSTSIZE];
  int		port;
  char 		sysstring[256];
  fd_set          ready;                  // polling flags
  struct  timeval wait;                   // time out




  /* Establish a new socket to listen on	*/
  if ((sock= establish( host, &port )) < 0) {  /* plug in the phone */
    perror("establish");
    exit(1);
  }
  fprintf(stderr,"DNS server socket established on %s port %d\n", host , port);

  /* initialize dns list 	*/
  /* listen with a queue of 5	*/
  init_dns_list();
  listen( sock , 5);

  /* setup DNS_environment		*/
  /* advertise DNS host and port	*/
  sprintf(sysstring,"%s=%s_%d.",MYDNS, host, port);
  
  /* try and set the environment variable */
  if ( putenv(sysstring) != 0)
   fprintf(stderr,"could not set env %s\n",MYDNS);
  
  /* poll every usec for a connection	*/
  wait.tv_sec = 0;
  wait.tv_usec = 100;


   do {                          /* loop for phone calls */

 	FD_ZERO(&ready);
        FD_SET(sock, &ready);


	/* select socket- does anyone want to connect?	*/
        if (select(sock+1, &ready,0,0,&wait) < 0) {
           fprintf(stderr,"continue call 1\n");
           perror("select");
           continue;
        }

	/* If a connection is pending then get it	*/
        if (FD_ISSET(sock, &ready) > 0)
	{

    	     if ((msgsock = get_connection(sock)) < 0) 
	     { /* get a connection */
		fprintf(stderr,"failed getting connection\n");
      	 	if (errno == EINTR)             /* EINTR might happen on accept(), */
      		perror("accept");               /* bad */
      		exit(1);
    	     }

		/* process the request	*/
        	rval = process_dns_requests( msgsock );
		/* close the socket	*/
		close(msgsock); /* atomic request */
	}

      } while(1);
}

/****************************************************************/
/* process_dns_requests						*/
/*								*/
/* input: int-sock						*/
/* out: int-status						*/
/*								*/
/*	This function processes the new connection preforming	*/
/* any of the three services the dns server provides, add,	*/
/* retrieve, withdraw binding of a server. returns 0 for a 	*/
/* successful request and -1 for a failed request.		*/
/*								*/
/* called by: DNS_server main					*/
/* calls: dns_lookup, add_dns_entry, dns_remove  */
/****************************************************************/
int process_dns_requests( int sock )
{

char    	command[CMDSIZE];
int     	Response;
char		entry_name[ENTRYSIZE];
int		entry_length;
my_handle_t 	new_bind;


	 bzero(command,3);
    	 read_data( sock, command, 2 );

	 if ( strcmp( command , ADD_DNS_ENTRY) == 0)
	 {

		entry_length = read_int(sock);
		read_data( sock, entry_name, entry_length);
		
		Response = dns_lookup( entry_name, &new_bind);
		// check to see if entry exists in dns list
		// return 0 or -1

	        // if it already exists then fail
		if ( Response >= 0)
		{  write_int( sock, -1);
	           return(-1);
		}
	     
		 write_int( sock, 0);

		read_data( sock, &new_bind, sizeof(my_handle_t));

		add_dns_entry( entry_name, new_bind );
		return(0);

	}
	else if ( strcmp( command , GET_DNS_ENTRY ) == 0)
        {

		entry_length = read_int(sock);
                read_data( sock, entry_name, entry_length);
                
	 	 Response = dns_lookup( entry_name, &new_bind);
                 // check to see if entry exists in dns list
                 // return 0 or -1

		write_int(sock, Response);

	        if (Response >= 0)
                 write_data( sock, &new_bind, sizeof(my_handle_t));
		return(0);

	
	}
	else if ( strcmp( command , DEL_DNS_ENTRY ) == 0)
        {

		entry_length = read_int(sock);
                read_data( sock, entry_name, entry_length);
                
                Response = dns_remove( entry_name );
                 // check to see if entry exists in dns list
                 // return 0 or -1

	        write_int(sock, Response);
		return(0);

	}
	return(-1); // denied
}

/****************************************************************/
/* init_dns_list						*/
/*								*/
/* input: none							*/
/* output: none							*/
/*								*/
/*	This function makes sure all old memory is freed from	*/
/* the dns_list then recreates the entry list with 0 entries	*/
/* in it. It initializes the list.				*/
/*								*/
/* called by: DNS_server-main					*/
/* calls: destroy_dns_list					*/
/****************************************************************/
void init_dns_list( void )
{

	destroy_dns_list();

	DNS_list = (entrylist *)calloc(1,sizeof(entrylist));
	DNS_list->numentry = 0;

}



/****************************************************************/
/* destroy_dns_list						*/
/*								*/
/* input: none							*/
/* output: none							*/
/*								*/
/* This frees all memory associated with the dns entry list	*/
/*								*/
/* called by: init_dns_list					*/
/* calls: none							*/
/****************************************************************/
void	destroy_dns_list( void )
{
        if (DNS_list != NULL)
        {
           if (DNS_list->entry != NULL)
            free(DNS_list->entry );

           free(DNS_list);
        }
}



/****************************************************************/
/* dns_lookup							*/
/*								*/
/* input: char *entry_name, my_handle_t *new_bind		*/
/* output: int success/fail					*/
/*								*/
/*   This takes an entry name and preforms a linear search	*/
/* through the dns list in order to find a match. If a match if */
/* found then the binding information is returned by reference  */
/* and 0-success is returned by the function. If the entry name */
/* is not found then the return value is 0			*/
/*								*/
/* called by: process_dns_requests				*/
/* calls: none							*/
/****************************************************************/
int     dns_lookup( char *entry_name, my_handle_t *new_bind)
{
int	loop;

	if (DNS_list == NULL)
	{  fprintf(stderr,"DNS_list not initialized\n");
           return(-1);
        }

	if (DNS_list->numentry <= 0)
	{ 
	  return(-1);
        }

	for (loop = 0; loop < DNS_list->numentry; loop++)
	{
	  if ( strcmp(DNS_list->entry[loop].entryname, entry_name) == 0)
	  {
	    *new_bind = DNS_list->entry[loop].handle;
	    return(0);
	  }
	}
	return(-1);

}

/****************************************************************/
/* add_dns_entry						*/
/*								*/
/* input: char *entry_name, my_handle_t new_bind		*/
/* output: int success/fail					*/
/*								*/
/*  This function assumes that the entryname is not in the	*/
/* list (one must call dns_lookup first to know for sure). It	*/
/* adds the entry name and the binding information to the	*/
/* end of the list and increments the list counter. Returns	*/
/* 0 for success, 1 for fail.					*/
/*                                                              */
/* called by: process_dns_requests                              */
/* calls: none                                                  */
/****************************************************************/
int     add_dns_entry( char *entry_name, my_handle_t new_bind )
{

	if (DNS_list == NULL)
	  return(-1);	// list not initialized

	// allocate struct
	if (DNS_list->numentry == 0)
	  DNS_list->entry = (entrylist_struct *)calloc(1, sizeof(entrylist_struct));
	else
	  DNS_list->entry = (entrylist_struct *)realloc( DNS_list->entry,
			     (sizeof(entrylist_struct) * (DNS_list->numentry + 1))); 

	DNS_list->entry[DNS_list->numentry].handle = new_bind;
	strcpy(DNS_list->entry[DNS_list->numentry].entryname, entry_name);

	DNS_list->numentry++;
	return(0);


}

/****************************************************************/
/* dns_remove							*/
/*								*/
/* input: char *entry_name					*/
/* output: int success/fail					*/
/*                                                              */
/*  This function determines if the entry is in the dns_list	*/
/* and removes the entry from the list returning 0 if found.	*/
/* If the entry is not found then a -1 is returned leaving the	*/
/* list unmodified.						*/
/*								*/
/* called by: process_dns_requests                              */
/* calls: none                                                  */
/****************************************************************/
int     dns_remove( char *entry_name )
{
int	loop;

	if (DNS_list == NULL)
	  return(-1);

	if (DNS_list->numentry == 0)
	  return(-1);


	/* one entry - simply free the list	*/
	if (DNS_list->numentry == 1)
	{
	  if (strcmp(DNS_list->entry[0].entryname, entry_name) == 0)
          {
		free(DNS_list->entry);
		DNS_list->numentry = 0;
		return(0);
	  }
	return(-1);
	}


	/* more then one entry- find it a shift rest of list up */
	for (loop = 0; loop < DNS_list->numentry; loop++)
	{
	  if ( strcmp(DNS_list->entry[loop].entryname, entry_name) == 0)
          {
	    // found it
	    if ((loop+1) < DNS_list->numentry)
	    { //there is more to follow so over write
	      memcpy( &DNS_list->entry[loop], &DNS_list->entry[loop+1],
		(sizeof(entrylist_struct) * (DNS_list->numentry - (loop +1))));

	    }
	    DNS_list->numentry--;

	    DNS_list->entry = (entrylist_struct *)realloc( DNS_list->entry,
                             (sizeof(entrylist_struct) * DNS_list->numentry ));

   	    return(0);
          }
        }

	return(-1);
}
   
