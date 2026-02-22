#include "csapp.h"

#define MAX_SIZE 1000
#define MAX_LENGTH 25

typedef struct {
    char firstName[MAX_LENGTH];
    char lastName[MAX_LENGTH];
    char zipCode[MAX_LENGTH];
    char department[MAX_LENGTH];
    int salary;
} Struct_Employee_Info;

// Global Variables
int count = 0;
Struct_Employee_Info *employees = NULL;
int readcnt = 0;
sem_t mutex, w;

// Function Prototypes
char* searchByZipCode(const char *zipCode);
char* searchByName(const char *firstName, const char *lastName);
char* searchBySalary(int salary, const char *comparisonOperator);
void serverFunction(int connfd);
void *thread(void *vargp);

// Main function
int main(int argc, char *argv[])
{
    int listenfd, *connfdp;
    socklen_t clientlen;
    struct sockaddr_storage clientaddr;
    pthread_t tid;

    if (argc != 2) {
	fprintf(stderr, "usage: %s <port>\n", argv[0]);
	exit(0);
    }

    listenfd = Open_listenfd(argv[1]); //wrapper function that calls getadderinfo, socket, bind, and listen functions in the server side

    //Server runs in the infinite loop.
    //To stop the server process, it needs to be killed using the Ctrl+C key.
    while (1) {
        clientlen = sizeof(struct sockaddr_storage);
        connfdp = Malloc(sizeof(int));
        *connfdp = Accept(listenfd, (SA *) &clientaddr, &clientlen);
        Pthread_create(&tid, NULL, thread, connfdp);
    }
    free(employees);
    exit(0);
}

/* Thread routine */
void *thread(void *vargp) {
    int connfd = *((int *)vargp);
    Pthread_detach(pthread_self());
    Free(vargp);
    serverFunction(connfd);
    Close(connfd);
    return NULL;
}

void serverFunction(int connfd){
    //MAXLINE = 8192 defined in csapp.h
    char buffer[MAXLINE], firstName[MAXLINE], lastName[MAXLINE], salary[MAXLINE], comparator[MAXLINE], successMessage[MAXLINE]; 
    char zipCode[MAXLINE], department[MAXLINE];
    Sem_init(&mutex, 0, 1);
    Sem_init(&w, 0, 1);

    employees = malloc(MAX_SIZE * sizeof(Struct_Employee_Info));  // Allocate employees in here instead of globally
    if (!employees) {
        perror("Memory allocation failed");
        exit(EXIT_FAILURE);
    }

    // START of Loads data into struct section 
    FILE *file;
    char line[MAX_SIZE];

    file = fopen("records.csv", "r");
    if (file == NULL) {
        printf("Unable to open the file.\n");
        return;
    }

    // Adding the record from records.csv to the employees structure
    while (fgets(line, sizeof(line), file)) {
        if (strlen(line) < 5) continue;  // Skips empty lines
        sscanf(line, "%[^,],%[^,],%[^,],%[^,],%d",
               employees[count].firstName, employees[count].lastName,
               employees[count].zipCode, employees[count].department,&employees[count].salary);
        count++;
    }

    fclose(file);
    // END of Loads data into struct section
    
    size_t n;
    char *result = malloc(MAX_SIZE * sizeof(char));
    while (1) {
        //resetting the buffer
        bzero(buffer,MAXLINE);

        n = read(connfd, buffer, MAXLINE);
        if (n<0){
            perror("Read Error!!");
            return;
        }
        if (atoi(buffer) == 5) break;  // user input of 5 is terminate condition, so break out of interactive loop

        switch (atoi(buffer)) {
            // Add a record
            case 1:
                //resetting the buffer
                bzero(buffer,MAXLINE);

                // Start the lock outside the read for adding a record to force lock everyone out of the file while updating the file.
                P(&mutex);
                readcnt++;
                if (readcnt == 1) P(&w);
                V(&mutex);
                
                n = read(connfd, buffer, MAXLINE);  // Reads in the packet
                if (n<0) {
                    perror("Read Error!!");
                    return;
                }
                
                buffer[strcspn(buffer, "\n")] = 0;  // Removes end line character(there are a lot of these, so I will only comment on this one)
                
                sscanf(buffer, "%[^-]-%[^-]-%[^-]-%[^-]-%s", firstName, lastName, zipCode, department, salary);  // Seperates the packet into the data's respective variables

                // Makes sure no one tries to put in empty values
                if (strlen(firstName) < 1 || strlen(lastName) < 1 || strlen(zipCode) < 1 || strlen(department) < 1 || strlen(salary) < 1) {
                    result = "One of your records was saved as empty, please retry adding your record.\n";
                    strncpy(successMessage, result, MAXLINE-1);
                    successMessage[MAXLINE-1] = '\0';
                
                    break;
                }

                file = fopen("records.csv", "a");
                if (file == NULL) {
                    printf("Unable to open the file.\n");
                    return;
                }

                fprintf(file, "\n%s,%s,%s,%s,%s", firstName, lastName, zipCode, department, salary);  // Prints and saves the new record to the .csv file

                fclose(file);

                // Updates the current struct data with the new added in record
                sscanf(buffer, "%[^-]-%[^-]-%[^-]-%[^-]-%d", employees[count].firstName, employees[count].lastName, employees[count].zipCode, employees[count].department, &employees[count].salary);
                count++;

                result = "Record added Sucessfully!!\n";
                strncpy(successMessage, result, MAXLINE-1);
                successMessage[MAXLINE-1] = '\0';

                P(&mutex);
                readcnt--;
                if (readcnt == 0) V(&w);
                V(&mutex);
                
                break;
            // Search by first and last name
            case 2:
                //resetting the buffer
                bzero(buffer,MAXLINE);
                
                n = read(connfd, buffer, MAXLINE);
                if (n<0) {
                    perror("Read Error!!");
                    return;
                }
                
                P(&mutex);
                readcnt++;
                if (readcnt == 1) P(&w);
                V(&mutex);
                buffer[strcspn(buffer, "\n")] = 0;
                
                sscanf(buffer, "%[^-]-%s", firstName, lastName);  // Seperates the packet into the data's respective variables
                
                result = searchByName(firstName, lastName);  // Saves the output generated from searching by the user inputted name to write to the user
                strncpy(successMessage, result, MAXLINE-1);
                successMessage[MAXLINE-1] = '\0';

                //resetting the firstName
                bzero(firstName,MAXLINE);
                //resetting the lastName
                bzero(lastName,MAXLINE);

                P(&mutex);
                readcnt--;
                if (readcnt == 0) V(&w);
                V(&mutex);
                
                break;
            // Search by zip code
            case 3:
                //resetting the buffer
                bzero(buffer,MAXLINE);

                n = read(connfd, buffer, MAXLINE);
                if (n<0) {
                    perror("Read Error!!");
                    return;
                }

                P(&mutex);
                readcnt++;
                if (readcnt == 1) P(&w);
                V(&mutex);
                
                buffer[strcspn(buffer, "\n")] = 0;
                result = searchByZipCode(buffer);  // Saves the output generated from searching by the user inputted zip code to write to the user
                strncpy(successMessage, result, MAXLINE-1);
                successMessage[MAXLINE-1] = '\0';

                P(&mutex);
                readcnt--;
                if (readcnt == 0) V(&w);
                V(&mutex);

                break;
            // Search by salary
            case 4:
                //resetting the buffer
                bzero(buffer,MAXLINE);

                n = read(connfd, buffer, MAXLINE);
                if (n<0) {
                    perror("Read Error!!");
                    return;
                }

                P(&mutex);
                readcnt++;
                if (readcnt == 1) P(&w);
                V(&mutex);
                
                buffer[strcspn(buffer, "\n")] = 0;  
                
                sscanf(buffer, "%[^-]-%s", salary, comparator);  // Seperates the packet into the data's respective variables
                
                result = searchBySalary(atoi(salary), comparator);  // Saves the output generated from searching by the user inputted salary and operator to write to the user
                strncpy(successMessage, result, MAXLINE-1);
                successMessage[MAXLINE-1] = '\0';

                //resetting the salary
                bzero(salary,MAXLINE);
                //resetting the comparator
                bzero(comparator,MAXLINE);

                P(&mutex);
                readcnt--;
                if (readcnt == 0) V(&w);
                V(&mutex);
                
                break;
        }

        // For testing
        //printf("server received %ld bytes message\n", n);
        //printf("Message from Client: %s\n",buffer);

        P(&w);
        // Write the previously generated success message to the user
        n = write(connfd,successMessage,strlen(successMessage));
        if (n<0){
            perror("Write Error!!");
            return;
        }
        V(&w);
    }
    return;
}

char* searchByZipCode(const char *zipCode) {
    //creating a character array to store the result of the search operation
    char *result = malloc(MAX_SIZE * sizeof(char));
    
    bzero(result,MAX_SIZE);
    
    char *found = malloc(MAX_SIZE * sizeof(char));
    for (int i = 0; i < count; i++) {
        // If the two zipCode's equal each other, then save all that employee's data
        if (strcmp(zipCode, employees[i].zipCode) == 0) {
            sprintf(found, "%s,%s,%s,%s,%d\n", employees[i].firstName, employees[i].lastName, employees[i].zipCode, employees[i].department, employees[i].salary);
            strcat(result, found);
        }
    }
    free(found);

    if (strlen(result) == 0) result = "There are no available records that match that Zip Code.\n";  // If result is empty, that implies no results were found that matched the given criteria
    
    return result;
}

char* searchByName(const char *firstName, const char *lastName) {
    //creating a character array to store the result of the search operation
    char *result = malloc(MAX_SIZE * sizeof(char));
    
    bzero(result,MAX_SIZE);
    
    char *found = malloc(MAX_SIZE * sizeof(char));
    for (int i = 0; i < count; i++) {
        // If the names equal each other, then save all of that person's data
        if (strcmp(firstName, employees[i].firstName) == 0 && strcmp(lastName, employees[i].lastName) == 0) {
            sprintf(found, "%s,%s,%s,%s,%d\n", employees[i].firstName, employees[i].lastName, employees[i].zipCode, employees[i].department, employees[i].salary);
            strcat(result, found);
        }
    }
    free(found);

    if (strlen(result) == 0) result = "There are no available records that match that name.\n";  // If result is empty, that implies no results were found that matched the given criteria
    
    return result;
}

char* searchBySalary(int salary, const char *comparisonOperator) {
    //creating a character array to store the result of the search operation
    char *result = malloc(MAX_SIZE * sizeof(char));

    bzero(result,MAX_SIZE);
    
    char *found = malloc(MAX_SIZE * sizeof(char));
    
    // This whole if/else if chain does basically all the same thing, it checks which operator to use and then proceeds to use that operator to compare the given salary versus the salaries read in from the file.
    // If the structSalary operation passedInSalary is a true statement, then it adds that employee's info to the result char array, and if nothing is put into the result then print no matching records.
    if (strcmp(comparisonOperator, ">") == 0) {
        for (int i = 0; i < count; i++) {
            if (employees[i].salary > salary && employees[i].salary != 0) {
                sprintf(found, "%s,%s,%s,%s,%d\n", employees[i].firstName, employees[i].lastName, employees[i].zipCode, employees[i].department, employees[i].salary);
                strcat(result, found);
            }
        }
        if (strlen(result) == 0) result = "No matching records found.\n";  // If result is empty, that implies no results were found that matched the given criteria
    }
    else if (strcmp(comparisonOperator, "<") == 0) {
        for (int i = 0; i < count; i++) {
            if (employees[i].salary < salary && employees[i].salary != 0) {
                sprintf(found, "%s,%s,%s,%s,%d\n", employees[i].firstName, employees[i].lastName, employees[i].zipCode, employees[i].department, employees[i].salary);
                strcat(result, found);
            }
        }
        if (strlen(result) == 0) result = "No matching records found.\n";
    }
    else if (strcmp(comparisonOperator, ">=") == 0) {
        for (int i = 0; i < count; i++) {
            if (employees[i].salary >= salary && employees[i].salary != 0) {
                sprintf(found, "%s,%s,%s,%s,%d\n", employees[i].firstName, employees[i].lastName, employees[i].zipCode, employees[i].department, employees[i].salary);
                strcat(result, found);
            }
        }
        if (strlen(result) == 0) result = "No matching records found.\n";
    }
    else if (strcmp(comparisonOperator, "<=") == 0) {
        for (int i = 0; i < count; i++) {
            if (employees[i].salary <= salary && employees[i].salary != 0) {
                sprintf(found, "%s,%s,%s,%s,%d\n", employees[i].firstName, employees[i].lastName, employees[i].zipCode, employees[i].department, employees[i].salary);
                strcat(result, found);
            }
        }
        if (strlen(result) == 0) result = "No matching records found.\n";
    }
    else if (strcmp(comparisonOperator, "==") == 0) {
        for (int i = 0; i < count; i++) {
            if (employees[i].salary == salary && employees[i].salary != 0) {
                sprintf(found, "%s,%s,%s,%s,%d\n", employees[i].firstName, employees[i].lastName, employees[i].zipCode, employees[i].department, employees[i].salary);
                strcat(result, found);
            }
        }
        if (strlen(result) == 0) result = "No matching records found.\n";
    }
    else result = "Invalid operator\n";  // If it reaches the bottom of the chain then the operator was unrecognizable

    if (strlen(result) == 0) result = "No matching records found.\n";
    free(found);
    return result;
}