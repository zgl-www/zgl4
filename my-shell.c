#include<stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/wait.h>
#include<signal.h>
typedef struct {
    char* argv[200];
    int type;
}cdx;
int main()
{
    struct sigaction sa;
    sa.sa_flags=0;
    sa.sa_handler=SIG_IGN;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
    printf("Welcome to zgl-shell, the friendly interactive shell\n");
    char row[1024];
    while(1)
    {
        char path[200];
        if(getcwd(path, sizeof(path)) != NULL)
        {
            int len=strlen("/home/zgl");
            int len1=strlen(path)-len;
            if(strncmp(path,"/home/zgl",len)==0)
            {
                path[0]='~';
                memcpy(path+1,path+len,len1);
                path[len1+1]='\0';
            }
            printf("zgl-shell %s $ ", path);
        }
        else
        {
            fprintf(stderr,"zgl-shell \033[31m[1]\033[0m $ ");
        }
        fflush(stdout);
       if(fgets(row,1024,stdin)==NULL&&errno!=EINTR)
       {
        printf("\n");
        break;
       }
      row[strcspn(row, "\n")]='\0';
      if(row[0]=='\0')
      {
        continue;
      }
       char* argv[1000];
       int argc=0;
       char* token=strtok(row," \n");
       while(token!=NULL)
       {
          argv[argc++]=token;
          token=strtok(NULL," \n");
       }
       argv[argc]=NULL;
       if(argv[0]=="^C")
       {
        printf("\n");
       }
       if(strcmp(argv[0],"exit")==0)
       {
        break;
       }
       if(strcmp(argv[0],"cd")==0)
       {
           if(argc>2)
           {
            fprintf(stderr,"Too many args for cd command\n");
           }
           else
           {
            char path[1024];
            if(getcwd(path, sizeof(path)) != NULL)
            {
                setenv("PWD", path, 1);
            }
            else
            {
                perror("getcwd");
                continue;
            }
               if(argc==1)
               {
                  if(chdir(getenv("HOME"))==0)
                   {
                    char home[1024];
                    getcwd(home, sizeof(home));
                    setenv("PWD", home, 1);
                     setenv("OLDPWD", path, 1);
                   }
                   else
                     {
                          perror("chdir");
                     }
               }
               else if(strcmp(argv[1],"-")==0)
               {
                   char* oldpwd=getenv("OLDPWD");
                   char old_path[1024];
                   if(oldpwd!=NULL&&oldpwd[0]!='\0')
                   {
                    strcpy(old_path, oldpwd);
                       if(chdir(oldpwd)==0)
                       {
                        setenv("OLDPWD",path,1);
                       setenv("PWD",old_path,1);
                       }
                       else
                       {
                           perror("chdir");
                       }
                       printf("%s\n",old_path);
                   }
                   else
                   {
                       fprintf(stderr,"OLDPWD not set\n");
                   }
               }
               else
               {         
                        char old_path[1024];
                        char target[1024];
                        if(getcwd(old_path, sizeof(old_path))==NULL)
                        {
                            perror("getcwd");
                            continue;
                        }
                      if(strncmp(argv[1],"~",1)==0&&(argv[1][1]=='\0'||argv[1][1]=='/'))
                      {
                        snprintf(target, sizeof(target), "%s%s", getenv("HOME"), argv[1]+1);
                      }
                      else
                      {
                        snprintf(target, sizeof(target), "%s", argv[1]);
                      }
                        if(chdir(target)!=0)
                        {
                            perror("chdir");
                        }
                        else
                        {
                            char new_path[1024];
                            if(getcwd(new_path, sizeof(new_path)) == NULL)
                            {
                                perror("getcwd");
                                continue;
                            }
                            setenv("PWD", new_path, 1);
                             setenv("OLDPWD", old_path, 1);
                        }
               }    
            }
            continue;
    }
    int i=0;
    int flag=0;
    while(argv[i]!=NULL)
    {
        if(argv[i]=="<")
        {
            cdx c;
            c.type=1;
            for(int j=flag;j<i;j++)
            {
                strcpy(c.argv[j],argv[j]);
            }
            flag=i+1;
        }
        else if(argv[i]==">")
        {
            cdx c;
            c.type=2;
            for(int j=flag;j<i;j++)
            {
                strcpy(c.argv[j],argv[j]);
            }
            flag=i+1;  
        }
        else if(argv[i]==">>")
        {
            cdx c;
            c.type=3;
            for(int j=flag;j<i;j++)
            {
                strcpy(c.argv[j],argv[j]);
            }
            flag=i+1;
        }
        i++;
    }    
        pid_t pid=fork();
        if(pid<0)
        {
            perror("fork");
        }
        else if(pid==0)
        {
            struct sigaction sa;
            sa.sa_handler=SIG_DFL;
            sigaction(SIGINT,&sa,NULL);
            execvp(argv[0],argv);
            perror("execvp");
            exit(1);
        }
        else
          {
            int status;
            while(waitpid(pid,&status,0)==-1)
            {
                if(errno!=EINTR)
                {
                    perror("waitpid");
                    break;
                }
            }
          }
}
     return 0;
}