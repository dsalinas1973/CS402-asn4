/************************************************************************/
/* Course:              Computer Science 402a                           */
/* Assignment:          Assignment 3 - Client-Server News application   */
/* Instructor:          Michael J. Katchabaw                            */
/* Submitted by:        Micheal J. Rayner, David Salinas                */
/* Student Number:      1793694, 2516987                                */
/* Due Date:            Tuesday Nov. 12th				*/
/************************************************************************/

#include "standard.h"
#include "dbase.h"
#include "libmyrpc.h"    /* Header file with prototypes and types for */
#include "pthread.h"     /* the new RPC library.                      */     
#include "stub.h"

#define SERVER  "news_server"
extern int 	MYSERVERNUM;

/************************************************************************/
/* local prototypes							*/
/************************************************************************/
void get_quit();
void wait_for_quit();


/*********************************************************************/
/* This is the server initialization function.  To this, you'll need */
/* to add whatever other initialization tasks that need to be done:  */
/*                                                                   */
/*   - Initializing your article list and storage area.              */
/*   - Perhaps using wait_for_quit() in the newsgroup for the        */
/*     previous assignment to wait for the "q" to shutdown.          */
/*   - And so on.                                                    */ 
/*********************************************************************/
int main(int argc, char *argv[]) {

  my_handle_t 	binding_handle;
  char		server_name[128];

  /* waht server number am I? */

  if (argc != 2)
  {	fprintf(stderr,"usage: %s <server number>\n",argv[0]);
	exit(-1);
  }
 
  MYSERVERNUM = (int)atoi(argv[1]);

  if ((MYSERVERNUM < 0) || (MYSERVERNUM > 3))
  {  fprintf(stderr,"server number must be between 0 and 3\n");
     exit(-1);
  }

  /* Get binding information for server. */

  fprintf(stderr,"Getting new binding handle for server %d\n", MYSERVERNUM);
  
  if (my_rpc_get_handle(&binding_handle) != 0) {
   fprintf(stderr, "Error:  Could not create binding handle!\n");
   exit(1);

  }

      /* initialize the news server */
      if (!(Initnews()))
         Initdbase();
      fprintf(stderr,"DataBase, initialized\n");

      /* initalize the server vector */
      InitializeTime( &ServerVector );

   

   fprintf(stderr,"exporting service to DNS\n");

  /* Advertise to clients using name service. */
  sprintf(server_name, "%s%d", SERVER, MYSERVERNUM);

  if (my_rpc_ns_export(server_name, binding_handle) != 0) 
  {
    fprintf(stderr, "Error:  Could not export binding handle!\n");
    fprintf(stderr, " Trying to withdraw old handle\n");

    if ( my_rpc_ns_withdraw(server_name) != 0)
    {  fprintf(stderr,"could not withdraw old handle\n");
       exit(-1);
    }
 
    fprintf(stderr," re-exporting server\n");   
    if ( my_rpc_ns_export(server_name, binding_handle) != 0)
    {
       fprintf(stderr,"Export of server handle failed!  aborting server\n");
       exit(-1);
    }
  }

   fprintf(stderr,"listening for rp calls\n");

  /* Listen for remote procedure calls. */

  wait_for_quit();

  if (my_rpc_ns_listen(1) != 0) {
    fprintf(stderr, "Error:  Could not listen for incoming RPCs!!\n");
    exit(1);
  }

  /* We're done listening, so withdraw the service. */

   fprintf(stderr,"stoped listening cleaning up\n");

  if (my_rpc_ns_withdraw(server_name) != 0) {
    fprintf(stderr, "Error:  Could not withdraw binding handle!\n");
    exit(1);
  }

  exit(0);
}

/****************************************************************/
/* get_quit                                                     */
/*                                                              */
/*  IN - none, OUT - none                                       */
/*                                                              */
/*      this sits and spins waiting for someone on the server   */
/* side to type q and hit return. It then tells the server to   */
/* stop listening and the clean up code after FINAL is executed */
/*								*/
/* called by: wait_for_quit					*/
/* calls: my_rpc_stop_server_listening				*/
/****************************************************************/
void get_quit( void ) {

  char buf[100];

  fprintf(stderr, "Type q and [return] to kill server! \n\n");

  buf[0] = '\0';

  /* Wait for q and [return] to be entered at the terminal. */

  while(buf[0] != 'q')
    gets(buf);

  /* We got the key, so stop the server from listening.  This will  */
  /* cause a return from the rpc_server_listen() function.  See the */
  /* samples or book for details!                                   */

  fprintf(stderr,"telling to server to stop listening\n");
  my_rpc_stop_server_listening(NULL);
}

/****************************************************************/
/* wait_for_quit                                                */
/*                                                              */
/* IN - none, OUT - none                                        */
/*                                                              */
/*      this sets up a thread that has so sole unexciting       */
/* existance of waitng for some one to quit the server.         */
/* this is done so that the server is free to answer rpc        */
/* requests with other threads.                                 */
/*								*/
/* called by: server-main					*/
/* calls: pthread_create					*/
/****************************************************************/
void wait_for_quit() {

  pthread_t quit_thread;

  /* Create thread to wait for keypress.  This is done to avoid */
  /* holding the entire program up to wait!!!.                  */
 
  pthread_create(&quit_thread,
                 pthread_attr_default,
                 (pthread_startroutine_t) get_quit,
                 (pthread_addr_t) NULL);

  return;
}

