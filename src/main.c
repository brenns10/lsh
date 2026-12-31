/***************************************************************************//**

  @file         main.c

  @author       Stephen Brennan

  @date         Thursday,  8 January 2015

  @brief        LSH (Libstephen SHell)

*******************************************************************************/

#include <sys/wait.h>
#include <sys/types.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/*
  Defines
*/
#define HISTORY_MAX 100
typedef struct
{
  char *data[HISTORY_MAX];
  size_t head;
  size_t count;
} HistoryBuffer;
static HistoryBuffer history_buffer = {0};
/*
  Function Declarations for builtin shell commands:
 */
int lsh_cd(char **args);
int lsh_help(char **args);
int lsh_exit(char **args);
int lsh_hello(char **args);
int lsh_pwd(char **args);
int lsh_history(char **args);

/*
  Function Declarations for history command:
  */
int history_get_path(char *path, size_t size);
int history_save(void);
int history_load(void);
const char *history_get(size_t index);
size_t history_size(void);
/*
  List of builtin commands, followed by their corresponding functions.
 */
char *builtin_str[] = {
  "cd",
  "help",
  "exit",
  "hello",
  "pwd",
  "history"
};

int (*builtin_func[]) (char **) = {
  &lsh_cd,
  &lsh_help,
  &lsh_exit,
  &lsh_hello,
  &lsh_pwd,
  &lsh_history
};

int lsh_num_builtins() {
  return sizeof(builtin_str) / sizeof(char *);
}

/*
  Builtin function implementations.
*/

/**
   @brief Builtin command: change directory.
   @param args List of args.  args[0] is "cd".  args[1] is the directory.
   @return Always returns 1, to continue executing.
 */
int lsh_cd(char **args)
{
  if (args[1] == NULL) {
    fprintf(stderr, "lsh: expected argument to \"cd\"\n");
  } else {
    if (chdir(args[1]) != 0) {
      perror("lsh");
    }
  }
  return 1;
}

/**
   @brief Builtin command: print help.
   @param args List of args.  Not examined.
   @return Always returns 1, to continue executing.
 */
int lsh_help(char **args)
{
  int i;
  printf("Stephen Brennan's LSH\n");
  printf("Type program names and arguments, and hit enter.\n");
  printf("The following are built in:\n");

  for (i = 0; i < lsh_num_builtins(); i++) {
    printf("  %s\n", builtin_str[i]);
  }

  printf("Use the man command for information on other programs.\n");
  return 1;
}

#include <unistd.h>
/**
   @brief Builtin command: pwd.
   @param args List of args. Not examined.
   @return Always return 1, to continue executing.
 */
int lsh_pwd(char **args)
{
 #define LSH_PWD_BUFSIZE 128
 int bufsize = LSH_PWD_BUFSIZE;
 char *buffer =malloc(sizeof(char) * bufsize);
 if(buffer == NULL)
 {
  fprintf(stderr,"malloc failed");
  return 1;
 }
 if(getcwd(buffer,bufsize)==NULL)
 {
  fprintf(stderr,"getcwd failed");
  free(buffer);
  return 1; 
 }
 printf("Current directory: %s\n ",buffer);
 free(buffer);
 return 1;
}


/**
   @brief Add a new line to history.
   @param a const char *line
   @return nothing
 */
int history_add(const char *line)
{
	//1. Null or empty input
	if(line == NULL||*line == '\0')
	{
		return 1;
	}
	if(line[strspn(line,"\t\r\n")] == '\0')
	{
		return 1;
	}
	//2.malloc
	char *new_line = malloc(strlen(line) + 1);
	//3.*p NULL?
	if(new_line == NULL)
	{
		perror("malloc fail");
		return 1;
	}
	//4.copy string
	strcpy( new_line, line);
	if(history_buffer.count >= HISTORY_MAX)
	{
		free(history_buffer.data[history_buffer.head]);
		for(int i = 0; i < HISTORY_MAX - 1;i++)
		{
			history_buffer.data[i] = history_buffer.data[i+1];
		}
		history_buffer.count--;
	}
	history_buffer.data[history_buffer.count] = new_line;
	history_buffer.count++;
  return 0;
} 

/**
   @brief clear all history
   @param No param
   @return No return
 */
void history_clear(void)
{
	for(int i = 0;i < history_buffer.count;i++)
	{
		//realse string
		free(history_buffer.data[i]);
		history_buffer.data[i] = NULL;
	}
	history_buffer.count = 0;
}

size_t history_size(void)
{
  return history_buffer.count;
}

const char *history_get(size_t index)
{
	if(index >= history_buffer.count)
	{
		return NULL;
	}
	return history_buffer.data[index];
}

/**
   @brief built in:printf history command
   @param args
   @return 1:keep going
 */
int lsh_history(char **args)
{
	// if history -c
	if(args[1] == NULL)
	{
		for(int i = 0;i < history_buffer.count; i++)
		{
			printf("%s\n",history_get(i));
		}
		return 1;
	}
	if(strcmp(args[1],"-c") == 0)
	{
		history_clear();
		return 1;
	}
	return 1;
}

/**
 * @brief Get the history file path.
 * @param path Output buffer.
 * @param size Buffer capacity.
 * @return 0 on success, -1 on failure.
 */
 int history_get_path(char *path, size_t size)
 {
	 char *home = getenv("HOME");
	 if(home == NULL||*home == '\0')
	 {
    fprintf(stderr,"HOME is not set");
    return -1;
	 }
	 int ret = snprintf(path,size,"%s/.lsh_history",home);
   if(ret < 0 || (size_t)ret >= size)
   {
    fprintf(stderr,"path is too long");
    return -1;
   }
	 return 0;
 }

int history_load(void)
{
  char path[4096];
  if(history_get_path(path,sizeof(path)) != 0)
  {
    fprintf(stderr,"history_get_path failed");
    return -1;
  }
  FILE *fp = fopen(path,"r");
  if(fp == NULL)
  {
    fprintf(stderr,"fopen failed");
    return -1;
  }
  char *line = NULL;
  size_t len = 0;
  while(getline(&line,&len,fp) != -1)
  {
    line[strcspn(line, "\r\n")] = '\0';
    history_add(line);
  }
  free(line);
  fclose(fp);
  return 0;
}

int history_save(void)
{
    char path[4096];

    // 1. 调用history_get_path获取路径
  if(history_get_path(path,sizeof(path)) != 0)
  {
    fprintf(stderr,"history_get_path failed");
    return -1;
  }
    // 2. 判断路径获取是否成功

    // 3. 使用fopen打开文件
  FILE *fp = fopen(path,"w");
  if(fp == NULL)
  {
    fprintf(stderr,"fopen failed");
    return -1;
  }
    // 4. 判断文件是否打开成功

    // 5. 遍历history数组
  for(int i = 0;i < history_size();i++)
  {
    fprintf(fp,"%s\n",history_get(i));
  }
    // 6. 使用fprintf写入每条命令

    // 7. 检查写入结果并关闭文件
  fclose(fp);
    return 0;
}

/**
   @brief Builtin command: exit.
   @param args List of args.  Not examined.
   @return Always returns 0, to terminate execution.
 */
int lsh_exit(char **args)
{
  return 0;
}

/**
  @brief Builtin command: hello.
  @param args List of args.  Not examined.
  @return Always return 0, to show User infomation.
 */
int lsh_hello(char **args)
{
 //detect that argument is add in neccessary
 if(args[1] == NULL || args[2] == NULL)
 {
   fprintf(stderr,
           "Usage: hello <username> <id>\n");
   return 1;
 }
 // put out User infomation
 printf("\n");
 printf("Welcome to Linux!\n");
 printf("Username: %s\n",args[1]);
 printf("User ID: %s\n",args[2]);
 printf("\n");

 //return and receive cmd
 return 1;
}
/**
  @brief Launch a program and wait for it to terminate.
  @param args Null terminated list of arguments (including program).
  @return Always returns 1, to continue execution.
 */
int lsh_launch(char **args)
{
  pid_t pid;
  int status;

  pid = fork();
  if (pid == 0) {
    // Child process
    if (execvp(args[0], args) == -1) {
      perror("lsh");
    }
    exit(EXIT_FAILURE);
  } else if (pid < 0) {
    // Error forking
    perror("lsh");
  } else {
    // Parent process
    do {
      waitpid(pid, &status, WUNTRACED);
    } while (!WIFEXITED(status) && !WIFSIGNALED(status));
  }

  return 1;
}

/**
   @brief Execute shell built-in or launch program.
   @param args Null terminated list of arguments.
   @return 1 if the shell should continue running, 0 if it should terminate
 */
int lsh_execute(char **args)
{
  int i;

  if (args[0] == NULL) {
    // An empty command was entered.
    return 1;
  }

  for (i = 0; i < lsh_num_builtins(); i++) {
    if (strcmp(args[0], builtin_str[i]) == 0) {
      return (*builtin_func[i])(args);
    }
  }

  return lsh_launch(args);
}

/**
   @brief Read a line of input from stdin.
   @return The line from stdin.
 */
char *lsh_read_line(void)
{
#ifdef LSH_USE_STD_GETLINE
  char *line = NULL;
  ssize_t bufsize = 0; // have getline allocate a buffer for us
  if (getline(&line, &bufsize, stdin) == -1) {
    if (feof(stdin)) {
      exit(EXIT_SUCCESS);  // We received an EOF
    } else  {
      perror("lsh: getline\n");
      exit(EXIT_FAILURE);
    }
  }
  return line;
#else
#define LSH_RL_BUFSIZE 1024
  int bufsize = LSH_RL_BUFSIZE;
  int position = 0;
  char *buffer = malloc(sizeof(char) * bufsize);
  int c;

  if (!buffer) {
    fprintf(stderr, "lsh: allocation error\n");
    exit(EXIT_FAILURE);
  }

  while (1) {
    // Read a character
    c = getchar();

    if (c == EOF) {
      exit(EXIT_SUCCESS);
    } else if (c == '\n') {
      buffer[position] = '\0';
      return buffer;
    } else {
      buffer[position] = c;
    }
    position++;

    // If we have exceeded the buffer, reallocate.
    if (position >= bufsize) {
      bufsize += LSH_RL_BUFSIZE;
      buffer = realloc(buffer, bufsize);
      if (!buffer) {
        fprintf(stderr, "lsh: allocation error\n");
        exit(EXIT_FAILURE);
      }
    }
  }
#endif
}

#define LSH_TOK_BUFSIZE 64
#define LSH_TOK_DELIM " \t\r\n\a"
/**
   @brief Split a line into tokens (very naively).
   @param line The line.
   @return Null-terminated array of tokens.
 */
char **lsh_split_line(char *line)
{
  int bufsize = LSH_TOK_BUFSIZE, position = 0;
  char **tokens = malloc(bufsize * sizeof(char*));
  char *token, **tokens_backup;

  if (!tokens) {
    fprintf(stderr, "lsh: allocation error\n");
    exit(EXIT_FAILURE);
  }

  token = strtok(line, LSH_TOK_DELIM);
  while (token != NULL) {
    tokens[position] = token;
    position++;

    if (position >= bufsize) {
      bufsize += LSH_TOK_BUFSIZE;
      tokens_backup = tokens;
      tokens = realloc(tokens, bufsize * sizeof(char*));
      if (!tokens) {
		free(tokens_backup);
        fprintf(stderr, "lsh: allocation error\n");
        exit(EXIT_FAILURE);
      }
    }

    token = strtok(NULL, LSH_TOK_DELIM);
  }
  tokens[position] = NULL;
  return tokens;
}

/**
   @brief Loop getting input and executing it.
 */
void lsh_loop(void)
{
  char *line;
  char **args;
  int status;

  do {
    printf("> ");
    line = lsh_read_line();
    history_add(line);
    args = lsh_split_line(line);
    status = lsh_execute(args);

    free(line);
    free(args);
  } while (status);
}

/**
   @brief Main entry point.
   @param argc Argument count.
   @param argv Argument vector.
   @return status code
 */
int main(int argc, char **argv)
{
    int load_status = history_load();

    lsh_loop();

    if (load_status == 0)
    {
        history_save();
    }

    history_clear();

    return EXIT_SUCCESS;
}

