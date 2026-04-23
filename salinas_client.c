/************************************************************************/
/* Course:              Computer Science 402a                           */
/* Assignment:          Assignment 1- Client-Server News application    */
/* Instructor:          Michael J. Katchabaw                            */
/* Submitted by:        Micheal J. Rayner                               */
/* Student Number:      1793694                                         */
/* Due Date:            Tuesday Nov 12th				*/
/************************************************************************/
#include "standard.h"
#include "common.h"
#include "stub.h"
#include "client.h"
#include "libmyrpc.h"


/****************************************************************/
/* Function:    Main routine of Mclient.                        */
/* Input:	None		             			*/
/* Output: 	None						*/
/* Calls:	send_requests in salinas_client.c		*/
/* Called By:   None						*/
/* Description: This function simply calls the send_requests 	*/
/*		function which handles all the functionality of */
/*		the client process.				*/
/****************************************************************/
int main( int argc, char *argv[] )
{
int	chatval;

   // Initalize the time stamp
   InitializeTime( &ClientVector );
   chatval = send_requests( );
	return(0);
} 


/****************************************************************/
/* Function: send_requests.   		                        */
/*                                                              */
/* Input - int msgsock						*/
/* Output - int return value					*/
/*								*/
/* This function is infinite until the user quits the program.	*/
/* The user diaply is printed and an active group is choosen	*/
/* The user may then make requests which will be sent to the 	*/
/* server. The user will be prompted for any required data 	*/
/* and the necessary returned data from the server will be 	*/
/* displayed to the server.					*/
/*								*/
/* Called by: Mclient main                                      */
/* Calls: SetActiveGroup, DisplayGroupList, UserAddRecord,	*/
/* 	  all rpc calls						*/
/****************************************************************/
int	send_requests( void )
{
  char		command[3];		// command buffer
  char		tchr[100];		// temp line buffer
  int		Hangup = 0;		// return value
  short		GroupNum;		// group number
  GroupStruct	tmpGStruct;		// temp Group Struct
  int		loop;			// counter
  int		Fail;			// fail falg
  RecordStruct  tempRec;		// temp record
  char		*tmpmessage;		// message string
  int		MessageNum;		// message number
  static  int	ActiveGroup= 0;		// active group number
  int		Success;		// success flag
  char		AGString[40];		// name of active group
  int		cnt;			// counter
  group_list	 groups;		// this rocks
  message_string message;
  subject_list	 subject;
  int		 status;

   cnt = 0;
   while(1)
   { 
     bzero(tchr,100);
     strcpy(tchr, SetActiveGroup( cnt, &Success, &status));
     if (check_status(status) != 0)
     {  exit(1);  }
    
     if (Success == 0)
     {  
	ActiveGroup = cnt;
	strcpy( AGString, tchr );
	break;
     }
     cnt++;
   }


   DisplayClientMenu( );
   fprintf(stderr,"%s>",AGString);


   while ( !(Hangup) )
   {

	fgets(&tchr[0], 1024, stdin );

	switch(tchr[0])
	{
		case 'g':
		case '1':
		{
	  		list_groups(&groups, &status);
			if (check_status(status) != 0)
			  break;
		  	DisplayGroupList(groups.Group,groups.size);
			if (groups.size)
		  	 free(groups.Group);
 			break;
		}
		case 'p':
		case '2': // add a message

		   /* char */
		   tmpmessage = NULL;
		   tmpmessage = UserAddRecord( &tempRec, ActiveGroup);

		   message.message = (char *)calloc(1,tempRec.MsgSize);
		   memcpy(message.message, tmpmessage, tempRec.MsgSize);


        	   Fail = post_message(tempRec, &message, &status);
                        if (check_status(status) != 0)
			{
			   if (tmpmessage != NULL)
      		             free(tmpmessage);
                  	   free(message.message);
                           break;
			}


        	   if (Fail != 0)
        	   {
          	     fprintf(stderr,"Group %s does not exist\n",tempRec.GroupName);
        	     fprintf(stderr,"Message was not added to news server\n");
        	   }
        	   else
        	     fprintf(stderr,"\nMessage added to server\n\n");

		   if (tmpmessage != NULL)
	 	      free(tmpmessage);
		   free(message.message);
		   break;

	  case 'c':
	  case '3': 
	  		// delete a message 
		   fprintf(stderr,"Enter the message number to delete\n");
                   fgets(tchr, 80, stdin );
                   tchr[strlen(tchr) -1] = '\0';
                   MessageNum = (int)atoi(tchr);

		   
		   Fail = cancel_message((short)ActiveGroup,MessageNum, &status);
                        if (check_status(status) != 0)
                          break;
		   if (Fail)
		    fprintf(stderr,"%d is an invalid message number\n",MessageNum);
	           	   
		   break;

	  case 'l':
	  case '4': // get message headers
	  {
		   GroupNum = (short)ActiveGroup;
		   Fail = list_messages(GroupNum,&subject, &status);
                        if (check_status(status) != 0)
                          break;

		   if (Fail < 0)
		   { // no dice
		     fprintf(stderr,"Group number does not exist\n");
		   }
		   else
		   { // cool, read a group structure
		     fprintf(stderr,"\n%d subject headers for group %s:\n", subject.size, AGString);
		    
		     if (subject.size > 0)
		     { 
		      
		       // display the message subjects
		       for (loop = 0; loop < subject.size; loop++ )
		       {  
		  	  fprintf(stderr,"# %d> %s\n",subject.Header[loop].MessageNum,
				  subject.Header[loop].Subject );
		       }
		       fprintf(stderr,"\n");
		       // free the data
		       free(subject.Header);
		     }
		   }
		   break;
	  }
	  case 'm':
	  case '5':// get message

                    GroupNum = (short)ActiveGroup;

                    fprintf(stderr,"Enter the message number \n");
                    fgets(tchr, 80, stdin );
                    tchr[strlen(tchr) -1] = '\0';
                    MessageNum = (int)atoi(tchr);
                   		    
		    Fail = retrieve_message(GroupNum,MessageNum,&tempRec, &message, &status);
                        if (check_status(status) != 0)
                          break;

		    if (Fail  < 0)
		    {
			fprintf(stderr,"Request FAILED:- either group number or \n"
					" message number does not exist\n");
		    }
		    else
		    {
			fprintf(stderr,"this is the message\n");
			// write out header and message
			fprintf(stderr,"\n||Message #%d, in Group %d <%s>\n",tempRec.MessageNum,
				tempRec.GroupNum, tempRec.GroupName);
			fprintf(stderr,"||Owner <%s>\n",tempRec.Owner);
			fprintf(stderr,"||Date: < %d, %d, %d>\n",tempRec.month,
				tempRec.day, tempRec.year);
			fprintf(stderr,"||Subject <%s>\n\n",tempRec.Subject);

			fwrite(message.message,1,tempRec.MsgSize, stderr);
			fprintf(stderr,"\n");
			free(message.message);

		    }
		    

		   break;

	  case 'a':
	  case '6': // chang active group.
		    fprintf(stderr,"Enter the Group number you want to go to.\n");
                    fgets(tchr, 80, stdin );
                    tchr[strlen(tchr) -1] = '\0';
                    GroupNum = (short)atoi(tchr);

		    bzero(tchr,40);
	            strcpy(tchr, SetActiveGroup(GroupNum, &Success, &status));
                    if (check_status(status) != 0)
                          break;


		    if (Success == 0)
		    {  
		      // new active group
		      ActiveGroup = GroupNum;
		      strcpy(AGString, tchr);

		    }
		    else
		    { fprintf(stderr," %d is not a valid group num\n",GroupNum );
		    }
		    break;

	  case 'r':
	  case '7': // reply to a message

		    fprintf(stderr,"Enter the message to reply to\n");
                    fgets(tchr, 80, stdin );
                    tchr[strlen(tchr) -1] = '\0';
                    MessageNum = (int)atoi(tchr);

		    GroupNum = (short)ActiveGroup;
		    Fail = retrieve_message(GroupNum,MessageNum,&tempRec, &message, &status);
                        if (check_status(status) != 0)
                          break;

                    if (Fail < 0)
                    {
                        fprintf(stderr,"Request FAILED:- either group number or \n"
                                        " message number does not exist\n");
                    }
                    else
                    {
                        // write out header and message

		       tmpmessage = NULL;
		       tmpmessage = (char *)calloc(1, tempRec.MsgSize);
		       memcpy ( tmpmessage , message.message, tempRec.MsgSize);

			tmpmessage = (char *)UserReplyRecord( &tempRec,  tmpmessage );
			
		      free(message.message);
		      message.message=(char *)calloc(1,(unsigned)tempRec.MsgSize );
                      message.size = tempRec.MsgSize;
                      memcpy( message.message, tmpmessage, tempRec.MsgSize);

		     Fail = post_message(tempRec,&message, &status);
                        if (check_status(status) != 0)
                        {
			  if (tmpmessage != NULL)
                            free(tmpmessage);
                     	  free(message.message);
			  break;
			}

		     if (Fail)                   
                     {
                       fprintf(stderr,"Group %s does not exist\n",tempRec.GroupName);
                       fprintf(stderr,"Message was not added to news server\n");
                     }
                     else
                       fprintf(stderr,"\nMessage added to server\n\n");

                     if (tmpmessage != NULL)
                        free(tmpmessage);

		     free(message.message);
		   } 
		   break;

	  case 'q':
	  case 'Q': 
		    Hangup = 1;
		    break;

	  case '?':
	  case 'h': DisplayClientMenu( );
		    break;

	  case 'x': if (ClientBinding == LOCAL_BINDING)
		      { ClientBinding = RANDOM_BINDING;
			fprintf(stderr,"switching to random %d\n", ClientBinding);
		      }
		    else
		      { ClientBinding = LOCAL_BINDING;
			fprintf(stderr,"switching to local %d\n", ClientBinding);
                      } 

		    break;
	  
	  default : 
		    break;
	}

	
	 fprintf(stderr," Client [");
        for (loop = 0; loop < NUMSERVER; loop++ )
         fprintf(stderr,"%d,",ClientVector.Vector[loop]);
        fprintf(stderr,"]\n");

	fprintf(stderr,"%s>",AGString);

    }


   fprintf(stderr,"\n\n Terminating news client\n");
}

/****************************************************************/
/* Function: DisplayClientMenu					*/
/*                                                              */
/* Input - None							*/
/* Output - None						*/
/* Called by -send requests					*/
/*								*/
/* This simply displays the User menu				*/
/****************************************************************/
void DisplayClientMenu( void)
{

  fprintf(stderr,"\n402 News server\n");
  fprintf(stderr,"------MENU------\n");
  fprintf(stderr,"g,1) Display message Groups.\n");
  fprintf(stderr,"p,2) Post a new message to the news server.\n");
  fprintf(stderr,"c,3) Cacel a message on the news server\n");
  fprintf(stderr,"l,4) List message headers for active group\n");
  fprintf(stderr,"m,5) Read a message in the active group\n");
  fprintf(stderr,"a,6) Change active group\n");
  fprintf(stderr,"r,7) Reply to a message in active group\n");
  fprintf(stderr,"h,?) Help - This menu\n");
  fprintf(stderr,"q,Q) Quit - End news session\n\n");

}

/****************************************************************/
/* Function: DisplayGroupList					*/
/*                                                              */
/* Input - GroupStruct *groups, short NumGroups			*/
/* Output - None                                                */
/* Called by -send requests                                     */
/* 								*/
/* This displays the group list returned by the server.		*/
/****************************************************************/
void DisplayGroupList(GroupStruct * groups, short NumGroups)
{
int	loop;

	fprintf(stderr,"\n GROUPS AVAILABLE\n");
	for (loop = 0; loop < NumGroups; loop++ )
	{
	  fprintf(stderr,"GroupNumber %d> %-40s : %d messages\n",groups[loop].GroupNum, 
		  groups[loop].GroupName, groups[loop].NumMessage);
	}
	fprintf(stderr,"\n");
}

/****************************************************************/
/* Function: SetActiveGroup					*/
/*                                                              */
/* Input - short GroupNum, int *Success, int *status		*/
/* Output - Char * groupname, 					*/
/* Called by -send requests                                     */
/* Calls: test_group						*/
/*                                                              */
/* This contacts the server to determine if a group number is 	*/
/* The Success flag is set to indicate success and the Group	*/
/* Name is returned.						*/
/****************************************************************/
char *SetActiveGroup(short GroupNum, int *Success, int *status)
{

group_string	tstr;

	if ((*Success = test_group(GroupNum,&tstr, status)) < 0)
	  return(NULL);

	tstr.group[tstr.size] = '\0';
	return(tstr.group);
}
	
	


    




