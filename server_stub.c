#include "standard.h"
#include "dbase.h"
#include "stub.h"
#include "libmyrpc.h"

int MYSERVERNUM;

void VectorCompare( TVector TempVector );

void HandleRequests(char command[3],int msgsock)
{
 RecordStruct		tmpRec;
 message_string 	message;
 short 			GroupNum;
 int			MessageNum;
 RecordStruct		Record;
 subject_list		subject;
 group_list		group;
 int			Valid;
 int			Exist;
 GroupStruct		tmpGStruct;
 char			buffer[4096];
 CacheRecordStruct	tmpCRec;
 short			MaxHeaders;
 group_string		GroupName;
 int			size;
 int			status; 
 TVector		TempVector;
 int			loop;
 int			SendingServerNum;

	if ( (strcmp(command, "AM") == 0) || (strcmp(command, "SA") == 0) ) 
	{
		 read_data(msgsock, &TempVector, sizeof(TVector) );
		 if (strcmp(command, "SA") == 0)
		 {  SendingServerNum = read_int(msgsock);
		    TempVector.Vector[SendingServerNum]--;
		 }

	          // get client send
   		 read_data(msgsock, &tmpRec, sizeof(RecordStruct) );
		 size = read_int(msgsock);
		 message.message = (char *)calloc(1, size );
		 message.size = size;
		 read_data(msgsock,message.message,message.size);
		 


		 // vector - compare

		 VectorCompare( TempVector ); // blocking

		 if ( pthread_mutex_lock( &ConditionLock ) != 0)
		 { fprintf(stderr,"error locking mutex\n"); }

		 Valid = post_message(tmpRec,&message, &status);
		 check_status(status);

                  // send server info
                 write_int(msgsock, Valid);

		 if (Valid == 0)
		 {
		   if (strcmp(command, "SA") == 0)
                      ServerVector.Vector[SendingServerNum]++;
		   else
		      ServerVector.Vector[MYSERVERNUM]++;
		 }

                 if ((Valid == 0) && (strcmp(command, "AM") == 0))        
                   write_data(msgsock, &ServerVector, sizeof(TVector) );

		 if ( pthread_mutex_unlock( &ConditionLock ) != 0)
                 { fprintf(stderr,"error unlocking mutex\n"); }

		 if ((Valid == 0) && (strcmp(command, "AM")== 0))
		  if (RMpost_message(tmpRec, &message, &status) != 0)
		    check_status(status);


	}
	else if (strcmp(command,"RG") == 0)
	{
		 read_data(msgsock, &TempVector, sizeof(TVector) );

		 VectorCompare( TempVector ); // blocking

		 if ( pthread_mutex_lock( &ConditionLock ) != 0)
                 { fprintf(stderr,"error locking mutex\n"); }

		 list_groups( &group , &status);
                 check_status(status);

                 write_int(  msgsock, group.size );
                 size = group.size * sizeof(GroupStruct);

                 write_data( msgsock, group.Group, size );

		 write_data(msgsock, &ServerVector, sizeof(TVector) );


                 if ( pthread_mutex_unlock( &ConditionLock ) != 0)
                 { fprintf(stderr,"error unlocking mutex\n"); }
 

	}
	else if ( (strcmp(command,"DM") == 0) || (strcmp(command,"SD") == 0) )
	{

		read_data(msgsock, &TempVector, sizeof(TVector) );

	        if (strcmp(command,"SD") == 0)
		{  SendingServerNum = read_int(msgsock);
		   TempVector.Vector[SendingServerNum]--;
		}

		// compare element to element in vector. if any element of sender
		// is less than 


		GroupNum   = read_short(msgsock);
		MessageNum = read_int(msgsock);

		VectorCompare( TempVector ); // blocking

		 if ( pthread_mutex_lock( &ConditionLock ) != 0)
                 { fprintf(stderr,"error locking mutex\n"); }
	
		 Exist = cancel_message(GroupNum,MessageNum, &status);
                 check_status(status);
	
		 write_int(msgsock, Exist);

		 if (Exist == 0)
		 {
	 	   if (strcmp(command,"SD") == 0)
		    ServerVector.Vector[SendingServerNum]++;
		   else
		    ServerVector.Vector[MYSERVERNUM]++;
		 }

		 if ((Exist == 0) && (strcmp(command,"DM")== 0) )
		   write_data(msgsock, &ServerVector, sizeof(TVector) );

		  if ( pthread_mutex_unlock( &ConditionLock ) != 0)
                 { fprintf(stderr,"error unlocking mutex\n"); }


		if ( (Exist == 0) && (strcmp(command,"DM") == 0) )
		 if (RMcancel_message(GroupNum, MessageNum, &status) != 0)
                   check_status(status);

	}
	else if (strcmp(command,"DH") == 0)
	{
		read_data(msgsock, &TempVector, sizeof(TVector) );

		GroupNum   = read_short(msgsock);
		MaxHeaders = read_short(msgsock);
	
		VectorCompare( TempVector ); // blocking

		 if ( pthread_mutex_lock( &ConditionLock ) != 0)
                 { fprintf(stderr,"error locking mutex\n"); }


	 	 Valid = list_messages(GroupNum, &subject, &status);
                 check_status(status);
		
                 if (Valid)
                 {
                         write_int(msgsock, Valid);      // indicate success

                        write_int(msgsock, subject.size);

                        if (subject.size > 0)
                        write_data(msgsock,subject.Header,subject.size*sizeof(SubjectStruct));

			write_data(msgsock, &ServerVector, sizeof(TVector) );
                 }
                 else
                        write_int(msgsock, Valid);

		 if ( pthread_mutex_unlock( &ConditionLock ) != 0)
                 { fprintf(stderr,"error unlocking mutex\n"); }


	}
	else if (strcmp(command,"RM") == 0)
	{
 	  	// RETRIEVE A MESSAGE
 		read_data(msgsock, &TempVector, sizeof(TVector) );   

  	  	GroupNum   = read_short(msgsock);
  	   	MessageNum = read_int(msgsock);

		VectorCompare( TempVector ); // blocking

		 if ( pthread_mutex_lock( &ConditionLock ) != 0)
                 { fprintf(stderr,"error locking mutex\n"); }

		  Valid = retrieve_message(GroupNum, MessageNum, &Record, &message, &status);
                  check_status(status);
 
                  write_data(msgsock, &Record, sizeof(RecordStruct));

                  if (Valid >= 0)
                  {      write_data(msgsock,message.message,message.size*sizeof(char));
			 write_data(msgsock, &ServerVector, sizeof(TVector) );
		  }
		
		 if ( pthread_mutex_unlock( &ConditionLock ) != 0)
                 { fprintf(stderr,"error unlocking mutex\n"); }

	}
	else if (strcmp(command,"TG") == 0)
	{
 	  	// TESTING GROUPS
    
		read_data(msgsock, &TempVector, sizeof(TVector) );
  	  	GroupNum   = read_short(msgsock);
  	
		 VectorCompare( TempVector ); // blocking

		 if ( pthread_mutex_lock( &ConditionLock ) != 0)
                 { fprintf(stderr,"error locking mutex\n"); }


  	   	 Exist = test_group( GroupNum, &GroupName, &status);
                 check_status(status);

		 write_int(msgsock, Exist);

		 if (Exist == 0)
                 {
                  write_int(msgsock,GroupName.size);
                  if ( GroupName.size > 0)
                    write_data(msgsock,GroupName.group,GroupName.size);

		  write_data(msgsock, &ServerVector, sizeof(TVector) );

                 }

		 if ( pthread_mutex_unlock( &ConditionLock ) != 0)
                 { fprintf(stderr,"error unlocking mutex\n"); }

	}

	else
		printf("Command recieved not recognized\n");	


	fprintf(stderr," Server %d, [", MYSERVERNUM);
	for (loop = 0; loop < NUMSERVER; loop++ )
	 fprintf(stderr,"%d,",ServerVector.Vector[loop]);
	fprintf(stderr,"]\n");

}



/****************************************************************************************/
/*                                                                                    	*/
/* Routine:     post_message                                                            */
/*                                                                                      */
/* This is server to server - gossip- assume four since we will add vectors later.	*/
/****************************************************************************************/
int RMpost_message(RecordStruct tempRec, message_string *message, int *status)
{

 char   	command[3];
 int    	msgsock;
 int    	Fail;		// assume we don't fail
 int		Success = 0;
 char		server_name[256];
 int		loop;

		/* o.k. we need to know which server we are. and what are the names of the other
		   servers. we send the update to each of the other servers. no vectors yet
		   so the ordering will not matter.						*/

	       fprintf(stderr,"MYSERVERNUM = %d\n", MYSERVERNUM);


	      for (loop = 0; loop < NUMSERVER ; loop++ )
	      {
		if (loop != MYSERVERNUM )
		{

		   Fail = 0;
		   sprintf(server_name, "%s%d", SERVER, loop);
		   // open connection to other server
                   msgsock = OpenSocket(server_name, status);
                   if (msgsock <= 0)
                     Fail = -1;

		   if (Fail == 0)
		   {
                     bzero(command,3);
                     strcpy(command, "SA" );
                     write_data(msgsock, command, 2 );

		     if ( pthread_mutex_lock( &ConditionLock ) != 0)
                     { fprintf(stderr,"error locking mutex\n"); }

		     write_data(msgsock, &ServerVector, sizeof(TVector) );

		     write_int(msgsock, MYSERVERNUM);

                     // write the record
                     write_data(msgsock, &tempRec, sizeof(RecordStruct) );
                     write_int(msgsock, tempRec.MsgSize);
                     // now write the message
                     write_data(msgsock, message->message, tempRec.MsgSize );

                     Fail = read_int(msgsock);


		     if ( pthread_mutex_unlock( &ConditionLock ) != 0)
                     { fprintf(stderr,"error locking mutex\n"); }

                     close(msgsock);
		    }
		   if (Success == 0)
		    Success = Fail;   
		   Fail = 0;
		}
	      }
	return(Success);
}


int RMcancel_message(short GroupNum, int MessageNum, int *status)
{
 int    msgsock;
 char   tchr[80];
 char   command[3];
 int    Fail;
 int	Success = 0;
 char   server_name[256];
 int    loop;



		    /* o.k. we need to know which server we are. and what are the names of the other
                   servers. we send the update to each of the other servers. no vectors yet
                   so the ordering will not matter.                                             */

	      fprintf(stderr,"MYSERVERNUM = %d\n", MYSERVERNUM);

              for (loop = 0; loop < NUMSERVER ; loop++ )
              {
                if (loop != MYSERVERNUM )
                {

		   Fail = 0;
                   sprintf(server_name, "%s%d", SERVER, loop);
                   // open connection to other server
                   msgsock = OpenSocket(server_name, status);
                   if (msgsock <= 0)
                     Fail = -1;

                   if (Fail == 0)
                   {

                     bzero(command,3);
                     strcpy(command, "SD" );
                     write_data(msgsock, command, 2 );

		     if ( pthread_mutex_lock( &ConditionLock ) != 0)
                      { fprintf(stderr,"error locking mutex\n"); }

		     write_data(msgsock, &ServerVector, sizeof(TVector) );
		     write_int(msgsock, MYSERVERNUM);

                     write_short(msgsock,(short)GroupNum);
                     write_int(msgsock, MessageNum );

                     Fail = read_int(msgsock);


		     if ( pthread_mutex_unlock( &ConditionLock ) != 0)
                      { fprintf(stderr,"error locking mutex\n"); }

                     close(msgsock);
		   }
		   if (Success == 0)
                    Success = Fail;
                   Fail = 0;
                }
              }
        return(Success);
}



void VectorCompare( TVector TempVector )
{
int loop;

	for (loop = 0; loop < NUMSERVER; loop++ )
	  while( (TempVector.Vector[loop] > ServerVector.Vector[loop] ) );

}
   



