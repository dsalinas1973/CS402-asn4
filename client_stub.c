/************************************************************************************************/
/*												*/
/*CLIENT STUB CODE:										*/
/*	This code simulates RPCs made by the client code.  When the client wishes to make a 	*/
/*	"faux" DCE RPC it calls these routines.  They share the same header file as the 	*/
/*	cooresponding serve stub code.  Thus giving the appearence of a single routine called	*/
/*	'post_message', or 'retrieve_message'.  The client calls these routines, which through	*/
/*	sockets, communicates to its coresponding server_stub routine that it wishes to post a	*/
/*	message (or whatever the RPC is), which then manipulates the database, and then		*/
/*	indicates whether the routine failed or succeded.					*/
/*												*/
/*												*/
/*												*/
/************************************************************************************************/


#include "standard.h"
#include "common.h"
#include "stub.h"
#include "common_sock.h"
#include "libmyrpc.h"


/************************************************************************************************/
/*												*/
/* Routine:	post_message									*/
/* 												*/
/************************************************************************************************/
int post_message(RecordStruct tempRec, message_string *message, int *status)
{

 char	command[3];
 int 	msgsock;		   
 int 	Fail;
 char	rpc_server_name[MAXHOSTNAME];

		   strcpy( rpc_server_name, GetServerName());
		   if (rpc_server_name == NULL)
		   { fprintf(stderr,"can't find server to bind to dude\n");
		     exit(-1);
		   }

		   msgsock = OpenSocket(rpc_server_name, status);
		   if (msgsock <= 0)
	             return(-1);

	           bzero(command,3);
                   strcpy(command, "AM" );
                   write_data(msgsock, command, 2 );

		   write_data(msgsock, &ClientVector, sizeof(TVector) );

 		   // write the record
        	   write_data(msgsock, &tempRec, sizeof(RecordStruct) );
		   write_int(msgsock, tempRec.MsgSize);
        	   // now write the message
        	   write_data(msgsock, message->message, tempRec.MsgSize );

        	   Fail = read_int(msgsock);

		   if (Fail == 0 )
		    read_data(msgsock, &ClientVector, sizeof(TVector) );

		   close(msgsock);
        	   return(Fail);
}

int cancel_message(short GroupNum, int MessageNum, int *status)
{
 int	msgsock;
 char	tchr[80];
 char	command[3]; 
 int 	Fail;
 char   rpc_server_name[MAXHOSTNAME];

                   strcpy( rpc_server_name, GetServerName());
                   if (rpc_server_name == NULL)
                   { fprintf(stderr,"can't find server to bind to dude\n");
                     exit(-1);
                   }

                   msgsock = OpenSocket(rpc_server_name, status);
		   if ( msgsock <= 0 )
                     return(-1);

	           bzero(command,3);
                   strcpy(command, "DM" );
                   write_data(msgsock, command, 2 );


		   write_data(msgsock, &ClientVector, sizeof(TVector) );

		   write_short(msgsock,(short)GroupNum);
		   write_int(msgsock, MessageNum );

		   Fail = read_int(msgsock);

		   if (Fail == 0)
		     read_data(msgsock, &ClientVector, sizeof(TVector) );

		   close(msgsock);
		   return(Fail);
}

int retrieve_message(short GroupNum,int MessageNum, RecordStruct *tempRec, message_string  *message, int *status)
{
 char	tchr[80];
 char	command[3];
 int	msgsock;
 int	Fail = -1; // assume fail
 char   rpc_server_name[MAXHOSTNAME];

                   strcpy( rpc_server_name, GetServerName());
                   if (rpc_server_name == NULL)
                   { fprintf(stderr,"can't find server to bind to dude\n");
                     exit(-1);
                   }

                   msgsock = OpenSocket(rpc_server_name, status);
		    if (msgsock < 0)
                     return(Fail);


	   	    bzero(command,3);
                    strcpy(command, "RM" );  // send quit command
                    write_data(msgsock, command, 2 );

                    write_data(msgsock, &ClientVector, sizeof(TVector) );

		    write_short(msgsock, GroupNum);
		    write_int(msgsock, MessageNum);

		    read_data(msgsock, tempRec, sizeof(RecordStruct));
		    if (tempRec->GroupNum != GroupNum)
		    {
			close(msgsock);
			return(Fail);
		    }
		    else
		    {
			Fail = 0;
			message->message = (char *)calloc(1, tempRec->MsgSize );
			read_data(msgsock, message->message, tempRec->MsgSize );
			message->size = tempRec->MsgSize;

		        read_data(msgsock, &ClientVector, sizeof(TVector) );

		    }
		    close(msgsock);
		    return(Fail);
		    
}
	
int list_messages(short GroupNum, subject_list *subject, int *status)
{
 int		msgsock;
 char		command[3]; 
 int		MaxNumber;
 GroupStruct    tmpGStruct;
 int 		size;
 int		Fail = -1;
 char   	rpc_server_name[MAXHOSTNAME];

                   strcpy( rpc_server_name, GetServerName());
                   if (rpc_server_name == NULL)
                   { fprintf(stderr,"can't find server to bind to dude\n");
                     exit(-1);
                   }

                   msgsock = OpenSocket(rpc_server_name, status);
		   if (msgsock <= 0)
                     return(Fail);


       		
		   MaxNumber = 1024;
		   bzero(command,3);
                   strcpy(command, "DH" );
                   write_data(msgsock, command, 2 );


		   write_data(msgsock, &ClientVector, sizeof(TVector) );

		   // write the group request info
		   write_short(msgsock, GroupNum);
		   write_short(msgsock, MaxNumber);

		   if (read_int(msgsock) < 0)
		   { // no dice
		     close(msgsock);
		     return(Fail);
		   }
		   else
		   { // cool, read a group structure

		     size = read_int(msgsock);

		     if (size > 0)
		     {
		       // allocate space for subject headers
		       
		       subject->Header = (SubjectStruct *)calloc( size , sizeof(SubjectStruct));
		       
		       read_data(msgsock,subject->Header,(size * sizeof(SubjectStruct)));
			  	
		     }
		     subject->size = size;

		     read_data(msgsock, &ClientVector, sizeof(TVector) );
		   }
		Fail = 0;
		close(msgsock);		    
		return(Fail);
}

void list_groups(group_list *group, int *status)
{
 int 		msgsock;
 char		command[3];
 int		NumGroups;
 int		size;
 char   	rpc_server_name[MAXHOSTNAME];

                   strcpy( rpc_server_name, GetServerName());
                   if (rpc_server_name == NULL)
                   { fprintf(stderr,"can't find server to bind to dude\n");
                     exit(-1);
                   }

                   msgsock = OpenSocket(rpc_server_name, status);
	           if (msgsock <= 0)
                   {
		    group = NULL;
		    return;
		   }


 		   bzero(command,3);
                   strcpy(command, "RG" );
		   write_data(msgsock, command, 2 );

		   write_data(msgsock, &ClientVector, sizeof(TVector) );

		   // o.k lets find out how many groups we are getting.
		   NumGroups = read_int(msgsock);
		   group->Group = (GroupStruct *)calloc(NumGroups , sizeof(GroupStruct));
		   read_data(msgsock, group->Group , (int)(sizeof(GroupStruct) * NumGroups ) );
		   group->size = NumGroups;

		   read_data(msgsock, &ClientVector, sizeof(TVector) );

		   close(msgsock);
}

int test_group(short GroupNum,group_string *GroupName, int *status)
{
 int	msgsock;
 char	command[3];
 int	size;
 int	Fail = -1;
 char   rpc_server_name[MAXHOSTNAME];

        strcpy( rpc_server_name, GetServerName());
        if (rpc_server_name == NULL)
        { fprintf(stderr,"can't find server to bind to dude\n");
          exit(-1);
        }

        msgsock = OpenSocket(rpc_server_name, status);
	if (msgsock <= 0)
          return(Fail);

	bzero(command,3);
        strcpy(command,"TG");
        write_data(msgsock, command,2);
        
	write_data(msgsock, &ClientVector, sizeof(TVector) );

	write_short(msgsock,GroupNum);
	
	Fail = read_int(msgsock);
	
	if (!Fail)
	{ 
          size = read_int(msgsock);
	  GroupName->size = size;
	  GroupName->group = NULL;
	  if (size > 0)
          {
	   GroupName->group = (char *)calloc(1,(GroupName->size + 1));
	   read_data(msgsock,GroupName->group, GroupName->size);	
	  }
	  read_data(msgsock, &ClientVector, sizeof(TVector) );

	}
	else
	{ 

	 GroupName->size = 0;
	 GroupName->group = NULL;
	}
	
 	close(msgsock);	
	
	return(Fail);
}



char *GetServerName( void )
{
char		local_host[MAXHOSTNAME+1];
my_handle_t 	binding_handle;
char		server_name[128];
int		loop;
time_t		newtime;
int		servernum;

   fprintf(stderr,"binding is %d\n",ClientBinding);

   // determine what type of binding is being used
   if ( ClientBinding == LOCAL_BINDING )
   {
      // using local server.
      if (LocalIsKnown == TRUE)
	 return( LocalServerName );


      gethostname(local_host , MAXHOSTNAME);           /* who are we? */
 
      for (loop = 0; loop < NUMSERVER; loop ++)
      {
        sprintf(server_name,"%s%d", SERVER, loop );
        if (my_rpc_ns_import( server_name, &binding_handle) != 0)
        {  fprintf(stderr,"could not import %s\n", server_name);
	}
	else
	  if (strcmp( binding_handle.Name, local_host ) == 0)
	  {  strcpy( LocalServerName , server_name);
	     LocalIsKnown = TRUE;
	     return( LocalServerName );
	  }
	
      }
    
      return(NULL);

   }
   //  else assume random

	fprintf(stderr,"random\n");
	time (&newtime );
	
	servernum = ((int)newtime)%NUMSERVER;

        sprintf(server_name,"%s%d", SERVER,servernum   );
        
   return( server_name );
}


