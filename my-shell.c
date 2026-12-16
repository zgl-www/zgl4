#include<stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/wait.h>
#include<signal.h>
#include <fcntl.h>
typedef struct {
    char* argv_e[200];
    char* in_file;
    char* out_file;
    int type;
}cdx;
static void sigint_handler(int sig){
    (void)sig;
    write(STDOUT_FILENO,"\n",1);
}
int main()
{
    struct sigaction sa;
    sa.sa_flags=0;
    sa.sa_handler=sigint_handler;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
    printf("Welcome to zgl-shell, the friendly interactive shell\n");
    char row[1024];
    while(1)
    {
        while(waitpid(-1,NULL,WNOHANG)>0);
         int behind=0;
        char path[200];
        if(getcwd(path, sizeof(path)) != NULL)
        {
            char* pp=getenv("HOME");
            int len=strlen(pp);
            int len1=strlen(path)-len;
            if(strncmp(path,pp,len)==0)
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
       if(fgets(row,1024,stdin)==NULL)
       {
        if (feof(stdin)!=0) {
        printf("\n");
        break;
    }
        if(errno==EINTR)
        {
            clearerr(stdin);
            continue;
        }
        perror("fgets");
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
        if(strcmp(token,"&")==0)
        {
            behind=1;
            token=strtok(NULL," \n");
            continue;
        }
          argv[argc++]=token;
          if(strcmp(argv[argc-1],"&")==0)
            behind=1;
          token=strtok(NULL," \n");
       }
       argv[argc]=NULL;
       if(behind==1&&argc==0)
       continue;
       int z=0;
       while(argv[z]!=NULL)
       {
        if(strcmp(argv[z],"~")==0)
        {
            char* pp=getenv("HOME");
            argv[z]=pp;
        }
        z++;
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
    int c_len=0;
    cdx c[200];
    while(i<argc){
        int argc_e=0;
    c[c_len].in_file=NULL;
    c[c_len].out_file=NULL;
    c[c_len].type=0;
    while(argv[i]!=NULL)
    {
        if(strcmp(argv[i],"|")==0)
        break;
        if(strcmp(argv[i],"<")==0)
        {
            if(argv[i+1]!=NULL)
            {
               c[c_len].in_file=argv[i+1];
               i+=2;
            }
            else
            {
                fprintf(stderr,"Syntax error: expected filename after <\n");
                break;
            }
        }
        else if(strcmp(argv[i],">")==0)
        {
            if(argv[i+1]!=NULL)
            {
                c[c_len].type=1;
            c[c_len].out_file=argv[i+1];
                i+=2;
            }
            else
            {
                fprintf(stderr,"Syntax error: expected filename after >\n");
                break;
            }
        }
        else if(strcmp(argv[i],">>")==0)
        {
            if(argv[i+1]!=NULL)
            {
                c[c_len].type=2;
                c[c_len].out_file=argv[i+1];
                i+=2;
            }
            else
            {
                fprintf(stderr,"Syntax error: expected filename after >>\n");
                break;
            }
        }
        else
        {
            c[c_len].argv_e[argc_e++]=argv[i];
            i++;
        }
    }
    c[c_len].argv_e[argc_e]=NULL;
    c_len++;
    i++;
}
int pipefd[c_len][2];
pid_t pids[c_len];
int pipe_err[c_len-1];
for(int i=0;i<c_len-1;i++)
pipe_err[i]=0;
for(int i=0;i<c_len-1;i++)
{
      if(pipe(pipefd[i])==-1)
      {
        pipe_err[i]=-1;
        perror("pipe");
      for(int j=0;j<i;j++)
      {
        close(pipefd[j][0]);
        close(pipefd[j][1]);
      }
      continue;
    }
}
    for(int k=0;k<c_len;k++)
    {
        if(k<c_len-1&&pipe_err[k]==-1)
        continue;
        pid_t pid=fork();
        pids[k]=pid;
        if(pid<0)
        {
            perror("fork");
        }
        else if(pid==0)
        {
            struct sigaction sa;
            sa.sa_handler=SIG_DFL;
            sa.sa_flags=0;
            sigemptyset(&sa.sa_mask);
            sigaction(SIGINT,&sa,NULL);
            if(k!=c_len-1)
            {
                if(dup2(pipefd[k][1],STDOUT_FILENO)==-1)
                {
                    perror("dup2");
                    exit(1);
                }
            }
            if(k>0)
            {
                if(dup2(pipefd[k-1][0],STDIN_FILENO)==-1)
                {
                    perror("dup2");
                    exit(1);
                }
            }
            for(int i=0;i<c_len-1;i++)
            {
                close(pipefd[i][0]);
                close(pipefd[i][1]);
            }
            if(c[k].in_file!=NULL)
        {            
           int fd=open(c[k].in_file,O_RDONLY);
           if(fd==-1)
              {
                perror("open");
                exit(1);
              }
           if(dup2(fd,STDIN_FILENO)==-1)
           {
               perror("dup2");
               close(fd);
               exit(1);
           }
           close(fd);
        }
        if(c[k].out_file!=NULL)
        {
            int fd;
             if(c[k].type==1)
             fd=open(c[k].out_file,O_WRONLY|O_CREAT|O_TRUNC,0644);
             else
             fd=open(c[k].out_file,O_WRONLY|O_CREAT|O_APPEND,0644);
           if(fd==-1)
              {
                perror("open");
                exit(1);
              }
           if(dup2(fd,STDOUT_FILENO)==-1)
           {
               perror("dup2");
               close(fd);
               exit(1);
           }
           close(fd);
        }
        if(c[k].argv_e[0]==NULL)
        exit(1);
            execvp(c[k].argv_e[0],c[k].argv_e);
            perror("execvp");
            exit(1);
        }
        }
        for(int i=0;i<c_len-1;i++)
            {
                close(pipefd[i][0]);
                close(pipefd[i][1]);
            }
            if(behind==0)
            {
                for(int i=0;i<c_len;i++)
                {
                  int status;
            while(waitpid(pids[i],&status,0)==-1)
            {
                if(errno!=EINTR)
                {
                    perror("waitpid");
                    break;
                }
            }
                }
        }
}
     return 0;
}