#include "csapp.h"

int main(int argc, char *argv[])
{
    int clientfd;  //file descriptor to communicate with the server
    char *host, *port;
    size_t n;

    char buffer[MAXLINE], packet[MAXLINE]; //MAXLINE = 8192 defined in csapp.h

    if (argc != 3)
    {
        fprintf(stderr, "usage: %s <host> <port>\n", argv[0]);
	   exit(0);
    }

    host = argv[1];
    port = argv[2];

    clientfd = Open_clientfd(host, port); //wrapper function that calls getadderinfo, socket and connect functions for client side

    while (1) {
        // All of this before the switch statement starts is for the user to decide which option they want to preform
        printf("\n(1) Add record\n(2) Search by Name\n(3) Search by Zip Code\n(4) Search by Salary\n(5) Terminate\nSelect an option [1,2,3,4 or 5]: ");

        // Resetting the buffer
        bzero(buffer,MAXLINE);

        // Getting the message from the user
        Fgets(buffer,MAXLINE,stdin);
        
        if (atoi(buffer) < 1 || atoi(buffer) > 5) {
            printf("Message From Server:\nInvalid option!!\n");
            continue; // user input of 5 is terminate condition, so break out of interactive loop
        }

        // Sending the option the user decided to the server
        n = write(clientfd,buffer,strlen(buffer));
        if(n<0){
            perror("Write Error!!");
            return(-1);
        }
        if (atoi(buffer) == 5) {
            printf("Message From Server:\nConnection Closed!!\n");
            break; // user input of 5 is terminate condition, so break out of interactive loop
        }

        /* 
        For the switch statement: fgets() is used to place the user's responce(s) into a buffer. Then, in the case of multiple responces needed from the user,
        the responces are concatenated together, each answer seperated by a '-'. The answers normally end in a '\n' character, but the '-' is used to replace that.
        Then after all the responces are gathered, the packet of answers from the user are sent to the server in one go.
        */
        switch (atoi(buffer)) {
            case 1:
                // First name
                //resetting the buffer
                bzero(buffer,MAXLINE);
            
                //getting a message from the user
                printf("\nEnter first name: ");

                //getting the message from the user
                Fgets(buffer,MAXLINE,stdin);
            
                buffer[strcspn(buffer, "\n")] = '-';  // Replaces the endline character

                strcat(packet, buffer);  // Adds answer to the packet

                // Last name
                //resetting the buffer
                bzero(buffer,MAXLINE);
            
                //getting a message from the user
                printf("Enter last name: ");

                //getting the message from the user
                Fgets(buffer,MAXLINE,stdin);
                buffer[strcspn(buffer, "\n")] = '-';

                strcat(packet, buffer);

                // Zip code
                //resetting the buffer
                bzero(buffer,MAXLINE);
            
                //getting a message from the user
                printf("Enter zip code: ");

                //getting the message from the user
                Fgets(buffer,MAXLINE,stdin);
                buffer[strcspn(buffer, "\n")] = '-';

                strcat(packet, buffer);

                // Department
                //resetting the buffer
                bzero(buffer,MAXLINE);
            
                //getting a message from the user
                printf("Enter department: ");

                //getting the message from the user
                Fgets(buffer,MAXLINE,stdin);
                buffer[strcspn(buffer, "\n")] = '-';

                strcat(packet, buffer);

                // Salary
                //resetting the buffer
                bzero(buffer,MAXLINE);
            
                //getting a message from the user
                printf("Enter salary: ");

                //getting the message from the user
                Fgets(buffer,MAXLINE,stdin);
                buffer[strcspn(buffer, "\n")] = ' ';

                strcat(packet, buffer);

                // Sends all answers, as a bundle of answers, all in one send
                n = write(clientfd,packet,strlen(packet));
                if (n<0){
                    perror("Write Error!!");
                    return(-1);
                }

                //resetting the packet
                bzero(packet,MAXLINE);

                break;
            case 2:
                // First name
                //resetting the buffer
                bzero(buffer,MAXLINE);
            
                //getting a message from the user
                printf("\nEnter first name: ");

                //getting the message from the user
                Fgets(buffer,MAXLINE,stdin);
                buffer[strcspn(buffer, "\n")] = '-';  // Replaces the endline character

                strcat(packet, buffer);  // Adds user's answer to the packet

                // Last name
                //resetting the buffer
                bzero(buffer,MAXLINE);
            
                //getting a message from the user
                printf("Enter last name: ");

                //getting the message from the user
                Fgets(buffer,MAXLINE,stdin);
                buffer[strcspn(buffer, "\n")] = ' ';

                strcat(packet, buffer);

                // Sends all answers, as a bundle of answers, all in one send
                n = write(clientfd,packet,strlen(packet));
                if (n<0){
                    perror("Write Error!!");
                    return(-1);
                }

                //resetting the packet
                bzero(packet,MAXLINE);
                
                break;
            case 3:
                //resetting the buffer
                bzero(buffer,MAXLINE);
            
                //getting a message from the user
                printf("\nPlease enter the Zip Code you wish to search by: ");

                //getting the message from the user
                Fgets(buffer,MAXLINE,stdin);

                //sending the message received from the user to the server
                n = write(clientfd,buffer,strlen(buffer));
                if (n<0){
                    perror("Write Error!!");
                    return(-1);
                }
                
                break;
            case 4:
                //resetting the buffer
                bzero(buffer,MAXLINE);
            
                //getting a message from the user
                printf("\nEnter Salary: ");

                //getting the message from the user
                Fgets(buffer,MAXLINE,stdin);
                buffer[strcspn(buffer, "\n")] = '-';  // Replaces the endline character

                strcat(packet, buffer);  // Adds user's answer to the packet

                //resetting the buffer
                bzero(buffer,MAXLINE);
            
                //getting a message from the user
                printf("Enter Comparision Type [’>’,’<’,’==’,’>=’,’<=’]: ");

                //getting the message from the user
                Fgets(buffer,MAXLINE,stdin);
                buffer[strcspn(buffer, "\n")] = ' ';

                strcat(packet, buffer);

                // Sends all answers, as a bundle of answers, all in one send
                n = write(clientfd,packet,strlen(packet));
                if (n<0){
                    perror("Write Error!!");
                    return(-1);
                }

                //resetting the packet
                bzero(packet,MAXLINE);
                
                break;
        }
	
    	//resetting the buffer
        bzero(buffer,MAXLINE);
	
        //waiting for the message from the server.
        //the message will be stored in buffer variable.
        n = read(clientfd,buffer,MAXLINE);
        if(n<0){
            perror("Read Error!!");
            return(-1);
        }

        printf("Message from Server:\n");
        //displaying the message in buffer on the console
        Fputs(buffer,stdout);
    }

    Close(clientfd);
    return 0;
}
