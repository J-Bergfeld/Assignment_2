#include<stdio.h>
#include<stdlib.h>
#include<stdint.h>
#include<string.h>
#include<sys/types.h>
#include<unistd.h>

char* uint32_to_str(uint32_t);

//Inode strcuture to represent a file or a directory
typedef struct{
	uint32_t inode;
	uint32_t parentNode;
	char type;
	char name[32];
} Inode;

Inode inodeList[1024];		//an array of inodes where each inode represents a file or a directory
size_t inodeCount = 0;		//a count of the number of inode in the list, initialized to zero
uint32_t currentInode = 0;	//a variable to hold and keep track of the current inode

void loadInodeList(const char *path){	//Read the inodeList from the file path to your inodeList array
	FILE *fp = fopen(path, "rb");	//open file in binary read mode
	if (fp == NULL){
		perror("File Not Found.");
		return;
	}

	inodeCount = fread(inodeList, sizeof(Inode), 1024, fp);	//reading inodes from file
	fclose(fp);
}

void saveInodeList(const char *path){	//writes the content of the inodeList to the file path
	FILE *fp = fopen(path, "wb");	//open file in binary write mode
	if (fp == NULL){
		perror("File Not Found.");
		return;
	}
	for (int i = 0; i<inodeCount; i++){
		if (fwrite(&inodeList[i], sizeof(Inode), inodeCount, fp) == -1){	//write inodes to file
			printf("Cannot Save iNode.\n");				//Error check
			return;
		}
	}
	fclose(fp);	//close file
}

void changeDirectory(const char *name){	  //iterates through the inodeList to search whether a directory with the name already exists
	for (int i=0; i<inodeCount; i++){
		if (inodeList[i].parentNode == currentInode && inodeList[i].type == 'd' && strcmp(inodeList[i].name, name) == 0){
			currentInode = inodeList[i].inode;	
			return;
		}
	}
	printf("Unable to find Directory.");
}

void listContents(){	//iterates through inodeList and print the members of those elements in the list for which the parentInode is the currentInode
	for (int i=0; i<inodeCount; i++){
		if (inodeList[i].parentNode == currentInode){
			printf("inode: %u, type: %c, name:%s\n", inodeList[i].inode, inodeList[i].type, inodeList[i].name);
		}
	}
}

void createDirectory(const char *name){
	if (inodeCount > 1023){		//Error check for inodeCount
		printf("Maximum Storage Limit Reached.\n");
		return;
	}
	
	for (int i = 0; i < inodeCount; i++){
		if((strcmp(inodeList[i].name,name) == 0) && inodeList[i].type == 'd' && currentInode == inodeList[i].parentNode){	//iterate through list of inodes to check if directory already exists or not
			printf("Directory Exists.\n");
			return;
		}
	}
	
	//creating a new inode with new inodeCount, setting parent.inode, type and its name
	Inode new;
	new.inode = inodeCount;
	new.parentNode = currentInode;
	new.type = 'd';
	strcpy(new.name, name);
	
	inodeList[inodeCount] = new;
	inodeCount++;
 	char* s = uint32_to_str(new.inode);	
	FILE* fp = fopen(s, "wb");
	free(s);
	s = NULL;
	fprintf(fp, "%d .\n%d ..\n",new.inode,new.parentNode);	//write . and .. inode values into file
	fclose(fp);
}

void createFile(const char *name){
		if (inodeCount > 1023){		//Error check for inodeCount
                	printf("Maximum Storage Limit Reached.\n");
                	return;
        	}

        for (int i = 0; i < inodeCount; i++){
               	if((strcmp(inodeList[i].name,name) == 0) && inodeList[i].type == 'f' && currentInode == inodeList[i].parentNode){	//iterate through list of inodes to check if file already exists or not
                       	printf("File Exists.\n");
                       	return;
               }
        }

	//creating a new entry for an inode in inodeList
        Inode new;
        new.inode = inodeCount;
        new.parentNode = currentInode;
        new.type = 'f';
        strcpy(new.name, name);

	//Creating a new file with its name and inode number
        inodeList[inodeCount] = new;
        inodeCount++;
        char* s = uint32_to_str(new.inode);
        FILE* fp = fopen(s, "wb");
	free(s);
	s = NULL;
        fprintf(fp, "%s",new.name);	//write into its filename
        fclose(fp);
}


char* uint32_to_str(uint32_t i){
	int length = snprintf(NULL, 0, "%u", i);
	if (length<0){
		 return NULL;
	}
	char* str = (char*) malloc(sizeof(char) * (length+1));
	if (str == NULL){
		 return NULL;
	}
	snprintf(str, length+1, "%u", i);
	return str;
}
	 


int main(int argc, char* argv[]){
	if (argc < 2){
		printf("Directory Not Found\n");
		return 0;
	} 

	loadInodeList(argv[1]);
	char name[32];
	char* buffer = NULL;
	size_t size = 0;
	ssize_t ch = 0;
	FILE* fp = stdin;
	while((ch = getline(&buffer,&size,fp)) > 0){
		if (strcmp(buffer,"ls\n") == 0){		//list contents
			listContents();
		}
		else if (strncmp(buffer,"cd",2) == 0){		//change directory
			if(ch <= 3){
				currentInode = 0;
			}
			else{
				strncpy(name, &buffer[3], ch - 4);
				name[ch-4] = '\0';
				changeDirectory(name);
			}	
		}
		else if(strncmp(buffer,"mkdir",5) == 0){	//create directory
			if (ch <= 6){
				printf("Enter Directory Name.\n");
			}
			else if (ch > 39){
				strncpy(name, &buffer[6], 31);
				name[31] = '\0';
				createDirectory(name);
				printf("Directory name entered was too long, new directory is made with the name: %s\n", name);	
			}
			else{	
                                strncpy(name, &buffer[6], ch - 7);
                                name[ch-7] = '\0';
                                createDirectory(name);
			}
		
		}
		 else if(strncmp(buffer,"touch",5) == 0){	//creates an empty file
                        if (ch <= 6){
				printf("Enter File Name.\n");
			}
			else if (ch >= 39){
                                strncpy(name, &buffer[6], 31);
                                name[31] = '\0';
                                createFile(name);
				printf("File name entered was too long, new file is made with the name: %s\n", name);
                        }
                        else{

                                strncpy(name, &buffer[6], ch - 7);
                                name[ch-7] = '\0';
                                createFile(name);
                        }
                }
		else if(strcmp(buffer,"exit\n") == 0){ 
			free(buffer); 
			buffer = NULL;  
			saveInodeList("inodes_list"); 
			break;
		}	
			
		free(buffer);
		buffer = NULL;
	}	
	
}
